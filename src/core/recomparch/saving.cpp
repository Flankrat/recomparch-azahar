// Copyright 2026 RecompArch contributors
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <condition_variable>
#include <ctime>
#include <filesystem>
#include <map>
#include <mutex>
#include <set>
#include <thread>
#include <vector>
#include <fmt/format.h>
#include "common/file_util.h"
#include "common/logging/log.h"
#include "common/string_util.h"
#include "core/recomparch/saving.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

namespace RecompArch {

namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;
using Microseconds = std::chrono::microseconds;
using namespace std::chrono_literals;

constexpr auto QUIET = 300ms;       // finished files wait until nothing was changed for so long
constexpr auto AT_MOST = 1s;        // ... but no longer than this after the last time
constexpr auto SAME_SAVE = 400ms;   // a file that is begun so soon after another belongs to the same save, perhaps
constexpr auto HALF_A_SAVE = 1s;    // a deleted file, or a new one without contents
constexpr auto KEPT_OPEN = 3s;      // a file that stays open and is written to for so long; and a rest between two saves
constexpr auto LONG_SAVE = 10s;     // ... that is new
constexpr auto LEFT_OPEN = 30s;     // ... that nobody has written to for so long
constexpr auto TO_STOP = 2s;        // for everything, from the player's Stop on
constexpr auto TO_FINISH = 1700ms;  // ... of that for the program to finish a file
constexpr auto AGAIN = 250ms;       // after a failure
constexpr auto TELL_AFTER = 2s;     // failing for so long, the player hears of it
constexpr u64 BIG = 64 * 1024 * 1024; // files that aren't copied without need

struct UnfinishedFile {
    std::string path;
    // deleted by the program; the file is still there
    bool gone = false;
    // what the disk has under this name was moved to another one: it isn't an old save that may have to come back
    bool moved = false;
    // being written: `now`, by so many openings. fresh: it doesn't come from the old contents
    std::string now;
    int writers = 0;
    bool fresh = false, changed = false, wrong = false;
    Microseconds begun{}, written{}; // the first writing since a rest, and the last one (console)
    // whole, not in its place yet. bare: just made, and nothing written into it
    std::string ready;
    bool bare = false;
    // whole and never put in its place, because the program has deleted the file or made it anew since: a
    // stop in the middle of that brings it back
    std::string last;
    // when it became ready, or was deleted (console), and the how-manieth change that was
    Microseconds since{};
    u64 order = 0;
    // the last time the disk had it as the program does; failures since then
    Clock::time_point put = Clock::now(), failed{}, failing{};
    bool putting = false;
    // set when the contents have got their place, or the program doesn't want them any more
    std::shared_ptr<bool> settled;
    // after a rename: `settled` of the file with the new name. Until then what the disk has under this one stays
    std::shared_ptr<bool> waits_for;
    // deleted while it was open, or the console is off: whatever comes doesn't count
    bool dead = false;
};
using File = std::shared_ptr<UnfinishedFile>;

static std::mutex s_lock;
static std::condition_variable s_changed;
static std::map<std::string, File> s_files; // by Key(path)
static std::string s_folder;                // "": switched off
static bool s_over = false;                 // the console is off: nothing is written any more
static std::function<void(const std::string&)> s_trouble;
static std::set<std::string> s_told; // files that the player has heard of; until they are saved
static std::thread s_thread;
static bool s_end = false;
static u64 s_count = 0;
static std::atomic<u64> s_begun{0}; // grows whenever a file's contents move to another file

static std::atomic<bool> s_console_counts{false};
static std::atomic<s64> s_console_time{0};  // since StartSaves
static Microseconds s_console_last{0};      // as ConsoleTime said it
static Microseconds s_active{-3600s};       // the program's last change to any file (console)
static u64 s_changes = 0;
static Clock::time_point s_stopping{};      // when the player stopped the program; 0: not yet

static Microseconds Now() {
    if (s_console_counts)
        return Microseconds(s_console_time);
    return std::chrono::duration_cast<Microseconds>(Clock::now().time_since_epoch());
}

static fs::path Native(const std::string& path) {
#ifdef _WIN32
    return fs::path(Common::UTF8ToUTF16W(path));
#else
    return fs::path(path);
#endif
}

/// One name for a file, whichever way it is written: slashes, "." and ".."
static std::string Key(const std::string& path) {
    std::string all = path;
#ifdef _WIN32
    std::replace(all.begin(), all.end(), '\\', '/');
    all = Common::ToLower(all);
#endif
    std::vector<std::string> parts;
    for (std::size_t at = 0; at <= all.size();) {
        const std::size_t end = std::min(all.find('/', at), all.size());
        const std::string part = all.substr(at, end - at);
        at = end + 1;
        if (part == ".." && !parts.empty())
            parts.pop_back();
        else if (!part.empty() && part != ".")
            parts.push_back(part);
    }
    std::string key = all.starts_with('/') ? "" : ".";
    for (const auto& part : parts)
        key += "/" + part;
    return key;
}

static bool OnDisk(const std::string& path) {
    std::error_code ec;
    return fs::is_regular_file(Native(path), ec);
}

static void Drop(std::string& path) {
    std::error_code ec;
    if (!path.empty())
        fs::remove(Native(path), ec);
    path.clear();
}

static std::string NewName() {
    return fmt::format("{}{}.new", s_folder, s_count++);
}

/// The bytes are on the disk itself, not only with the system
static bool Flush(const std::string& path) {
#ifdef _WIN32
    const HANDLE file = CreateFileW(Common::UTF8ToUTF16W(path).c_str(), GENERIC_WRITE,
                                    FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    // (some network drives can't: they have nothing more to give)
    const bool right = FlushFileBuffers(file) || GetLastError() == ERROR_INVALID_FUNCTION ||
                       GetLastError() == ERROR_NOT_SUPPORTED;
    CloseHandle(file);
    return right;
#else
    const int file = open(path.c_str(), O_RDONLY | O_CLOEXEC);
    if (file < 0)
        return false;
    const bool right = fsync(file) == 0 || errno == EINVAL || errno == ENOTSUP;
    close(file);
    return right;
#endif
}

/// from takes to's place in one step, also while somebody has the old one open
static bool Replace(const std::string& from, const std::string& to) {
#ifdef _WIN32
    const std::wstring source = Common::UTF8ToUTF16W(from);
    const std::wstring target = fs::absolute(Native(to)).make_preferred().wstring();
    const HANDLE file = CreateFileW(source.c_str(), DELETE | SYNCHRONIZE,
                                    FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                                    OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (file != INVALID_HANDLE_VALUE) {
        // FILE_RENAME_INFO with the name behind it. (Its first field is a union with Flags only in newer headers.)
        std::vector<u64> memory((sizeof(FILE_RENAME_INFO) + target.size() * sizeof(wchar_t)) / 8 + 1);
        auto* info = reinterpret_cast<FILE_RENAME_INFO*>(memory.data());
        *reinterpret_cast<DWORD*>(info) = 1 | 2; // REPLACE_IF_EXISTS, POSIX_SEMANTICS
        info->FileNameLength = static_cast<DWORD>(target.size() * sizeof(wchar_t));
        std::copy(target.begin(), target.end(), info->FileName);
        constexpr auto FileRenameInfoEx = static_cast<FILE_INFO_BY_HANDLE_CLASS>(22);
        const bool right = SetFileInformationByHandle(file, FileRenameInfoEx, info,
                                                      static_cast<DWORD>(memory.size() * 8)) != 0;
        CloseHandle(file);
        if (right)
            return true;
    }
    // (a disk that isn't NTFS doesn't know that way)
    return MoveFileExW(source.c_str(), target.c_str(),
                       MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    if (rename(from.c_str(), to.c_str()) != 0)
        return false;
    // (the new name is on the disk too)
    const int folder = open(fs::path(to).parent_path().c_str(), O_RDONLY | O_CLOEXEC);
    if (folder >= 0) {
        fsync(folder);
        close(folder);
    }
    return true;
#endif
}

static bool Copy(const std::string& from, const std::string& to) {
    std::error_code ec;
    fs::copy_file(Native(from), Native(to), fs::copy_options::overwrite_existing, ec);
    return !ec;
}

static void Tell(const std::string& path, const std::string& more = "") {
    const std::string text =
        fmt::format("{} can't be saved: the disk may be full, or another program holds the file. "
                    "What was saved before is still there.{}",
                    path.substr(path.find_last_of("/\\") + 1), more);
    LOG_ERROR(Service_FS, "a file can't be saved");
    if (s_trouble)
        s_trouble(text);
}

static void TellOnce(const std::string& path) {
    if (s_told.insert(Key(path)).second)
        Tell(path);
}

/// Only the name is left, by a rename
static bool MovedAway(const File& file) {
    return file->gone && file->moved && file->last.empty();
}

static bool Waits(const File& file) {
    return file->waits_for && !*file->waits_for;
}

static void Settle(const File& file) {
    if (file->settled)
        *file->settled = true;
    file->settled.reset();
}

static void Failed(const File& file) {
    const auto now = Clock::now();
    file->failed = now;
    if (file->failing == Clock::time_point{})
        file->failing = now;
    if (now - file->failing >= TELL_AFTER)
        TellOnce(file->path);
}

/// `ready` (or `last`) to its place. The lock is open meanwhile, unless keep_locked.
static bool Put(std::unique_lock<std::mutex>& lock, const File& file, bool keep_locked = false,
                bool put_last = false) {
    file->putting = true;
    const std::string from = put_last ? file->last : file->ready, to = file->path;
    if (!keep_locked)
        lock.unlock();
    const bool right = Flush(from) && Replace(from, to);
    if (!keep_locked)
        lock.lock();
    file->putting = false;
    if (right) {
        file->put = Clock::now();
        file->moved = false;
        file->failed = file->failing = {};
        s_told.erase(Key(file->path));
        Settle(file);
        if (put_last) {
            file->last.clear();
        } else {
            file->ready.clear();
            Drop(file->last);
            file->bare = false;
        }
        if (file->now.empty() && file->ready.empty() && !file->gone)
            s_files.erase(Key(file->path));
    } else {
        Failed(file);
    }
    s_changed.notify_all();
    return right;
}

/// A whole copy of what is being written, as `ready`
static bool Snapshot(const File& file) {
    std::string copy = NewName();
    if (!Copy(file->now, copy)) {
        Drop(copy);
        return false;
    }
    Drop(file->ready);
    file->ready = copy;
    file->order = ++s_changes;
    file->bare = false;
    file->changed = false;
    file->fresh = false; // (from now on it is written over its own older contents)
    return true;
}

/// Begun from nothing, and there is an older one that is whole
static bool OverOlder(const File& file) {
    return file->fresh && (OnDisk(file->path) || !file->ready.empty() || !file->last.empty());
}

/// Whether it is a file that stays open, not a save that is just being written
static bool StaysOpen(const File& file) {
    if (file->writers == 0 || !file->changed || file->wrong)
        return false;
    const bool left = Now() - file->written >= LEFT_OPEN;
    if (OverOlder(file)) {
        const auto size = [](const std::string& path) { return path.empty() || !OnDisk(path) ? 0 : FileUtil::GetSize(path); };
        return left && s_stopping == Clock::time_point{} &&
               size(file->now) >= std::max({size(file->path), size(file->ready), size(file->last)});
    }
    // (by the last writing, not by now: a program that hangs in the middle of a save has the file open too)
    return left || file->written - file->begun >= (file->fresh ? LONG_SAVE : KEPT_OPEN);
}

static File Find(std::unique_lock<std::mutex>& lock, const std::string& path) {
    const std::string key = Key(path);
    for (;;) {
        const auto it = s_files.find(key);
        if (it == s_files.end())
            return nullptr;
        if (!it->second->putting)
            return it->second;
        s_changed.wait(lock);
    }
}

/// The program has finished or deleted this file just now
static void Mark(const File& file) {
    file->since = s_active = Now();
    file->order = ++s_changes;
}

static File Add(const std::string& path) {
    auto file = std::make_shared<UnfinishedFile>();
    file->path = path;
    s_files[Key(path)] = file;
    return file;
}

/// By a rename: renamed has the contents now
static void AddGone(const std::string& path, const File& renamed) {
    const File file = Add(path);
    file->gone = true;
    if (!renamed->settled)
        renamed->settled = std::make_shared<bool>(false);
    file->waits_for = renamed->settled;
    file->moved = true;
    Mark(file);
}

/// Forgets what isn't in its place yet
static void Forget(const File& file) {
    file->dead = true;
    Settle(file);
    Drop(file->ready);
    Drop(file->now);
    Drop(file->last);
    s_files.erase(Key(file->path));
}

/// file, new, comes after old, which has begun anew or is deleted: it keeps old's newest whole version
static void ComesAfter(const File& file, const File& old) {
    if (!old)
        return;
    std::swap(file->last, old->ready.empty() || old->bare ? old->last : old->ready);
    file->put = old->put;
    file->failed = old->failed;
    file->failing = old->failing;
    std::swap(file->settled, old->settled);
    file->waits_for = old->waits_for;
    file->moved = old->moved;
}

/// In the order in which the program finished them
static std::vector<File> InOrder() {
    std::vector<File> files;
    for (const auto& [key, file] : s_files)
        files.push_back(file);
    std::stable_sort(files.begin(), files.end(),
                     [](const File& a, const File& b) { return a->order < b->order; });
    return files;
}

static void Work() {
    std::unique_lock lock(s_lock);
    while (!s_end) {
        s_changed.wait_for(lock, 50ms);
        for (const auto& file : InOrder()) {
            const auto now = Clock::now();
            if (s_end)
                break;
            if (file->dead || file->putting || now - file->failed < AGAIN)
                continue;
            // (a new file goes over a renamed one's old name after two seconds all the same: two that trade names
            // would wait for each other)
            if (Waits(file) && (file->gone || Now() - file->since < 2s))
                continue;
            // (deleted and made anew all the time: the finished ones count all the same)
            if (!file->last.empty() && now - file->put >= AT_MOST) {
                Put(lock, file, false, true);
                continue;
            }
            if (file->gone) {
                // (the player has stopped the program: what it hasn't written again by now stays)
                if (!MovedAway(file) && (Now() - file->since < HALF_A_SAVE || s_stopping != Clock::time_point{}))
                    continue;
                std::error_code ec;
                fs::remove(Native(file->path), ec);
                if (ec)
                    Failed(file);
                else
                    Forget(file);
            } else if (!file->ready.empty()) {
                // (bare: as with a deleted one)
                if (file->bare ? Now() - file->since >= HALF_A_SAVE && s_stopping == Clock::time_point{}
                               : Now() - s_active >= QUIET || now - file->put >= AT_MOST)
                    Put(lock, file);
            } else if (StaysOpen(file) && now - file->put >= KEPT_OPEN) {
                if (Snapshot(file))
                    Put(lock, file);
                else
                    Failed(file);
            }
        }
    }
}

void StartSaves(const std::string& folder, std::function<void(const std::string&)> trouble) {
    EndSaves(true);
    std::lock_guard lock(s_lock);
    s_over = false;
    std::error_code ec;
    fs::remove_all(Native(folder), ec);
    fs::create_directories(Native(folder), ec);
    if (!fs::is_directory(Native(folder), ec)) {
        LOG_ERROR(Service_FS, "no folder for unfinished files: files are written where they are");
        return;
    }
    s_folder = folder;
    if (s_folder.back() != '/')
        s_folder += '/';
    s_trouble = std::move(trouble);
    s_told.clear();
    s_stopping = {};
    s_console_counts = false;
    s_active = Now() - 1h;
    s_end = false;
    s_thread = std::thread(Work);
}

/// What can't go to its place isn't lost: beside the folder of the unfinished files
static void Keep(const File& file) {
    const std::string folder = s_folder.substr(0, s_folder.size() - 1) + "-kept";
    std::error_code ec;
    fs::create_directories(Native(folder), ec);
    const std::string name = fmt::format("{}/{}-{}", folder, std::time(nullptr),
                                         file->path.substr(file->path.find_last_of("/\\") + 1));
    if (Replace(file->ready, name))
        Tell(file->path, fmt::format(" The new one is kept as {}", name));
    else
        Tell(file->path);
}

void EndSaves(bool stopped) {
    {
        std::lock_guard lock(s_lock);
        s_end = true;
        s_changed.notify_all();
    }
    if (s_thread.joinable())
        s_thread.join();
    std::unique_lock lock(s_lock);
    if (s_folder.empty())
        return;
    if (stopped && s_stopping == Clock::time_point{})
        s_stopping = Clock::now() - 1s; // (it crashed)
    for (const auto& file : InOrder())
        if (stopped ? StaysOpen(file) : file->writers > 0 && file->changed && !file->wrong)
            Snapshot(file);
    // (something else may have an old file open for a moment)
    const auto until = s_stopping == Clock::time_point{} ? Clock::now() + 1s : s_stopping + TO_STOP;
    const auto files = InOrder();
    for (const auto& file : files) {
        if (stopped && !MovedAway(file) && (file->ready.empty() || file->bare)) {
            Drop(file->ready);
            std::swap(file->ready, file->last);
            file->gone = false;
        }
        if (file->ready.empty())
            continue;
        while (!Put(lock, file, true) && Clock::now() < until)
            std::this_thread::sleep_for(50ms);
        if (!file->ready.empty())
            Keep(file);
    }
    // (nobody waits any more for contents that the program has deleted under their new name)
    for (const auto& file : files)
        if (file->gone && !stopped)
            Settle(file);
    for (const auto& file : files) {
        // (renamed away, and the new name has got its place only now)
        std::error_code ec;
        if (file->gone && (!stopped || MovedAway(file)) && !Waits(file))
            fs::remove(Native(file->path), ec);
        file->dead = true;
    }
    s_files.clear();
    std::error_code ec;
    fs::remove_all(Native(s_folder), ec);
    s_folder.clear();
    s_trouble = nullptr;
    s_over = true;
}

bool IsSaving() {
    std::lock_guard lock(s_lock);
    return std::any_of(s_files.begin(), s_files.end(), [](const auto& entry) {
        const auto& file = *entry.second;
        return (file.gone && !MovedAway(entry.second)) || file.bare ||
               (file.writers > 0 && !file.wrong && Now() - file.written < QUIET);
    });
}

void ConsoleTime(Microseconds time) {
    std::lock_guard lock(s_lock);
    if (!s_console_counts) {
        // (what is under way goes on counting from here)
        const Microseconds before = Now();
        s_console_time = before.count();
        s_console_counts = true;
    } else {
        s_console_time += (time < s_console_last ? time : time - s_console_last).count();
    }
    s_console_last = time;
}

bool MayStop(Clock::duration waited) {
    {
        std::lock_guard lock(s_lock);
        if (s_stopping == Clock::time_point{})
            s_stopping = Clock::now() - waited;
    }
    if (IsSaving())
        return waited > TO_FINISH;
    std::lock_guard lock(s_lock);
    return Now() - s_active >= SAME_SAVE || waited > 1200ms;
}

FileState LookAtFile(const std::string& path) {
    std::lock_guard lock(s_lock);
    if (s_files.empty())
        return FileState::OnDisk;
    const auto it = s_files.find(Key(path));
    return it == s_files.end() ? FileState::OnDisk
           : it->second->gone  ? FileState::Gone
                               : FileState::Unfinished;
}

FileUtil::IOFile OpenForReading(const std::string& path) {
    std::unique_lock lock(s_lock);
    const File file = Find(lock, path);
    return FileUtil::IOFile(!file || file->gone    ? path
                            : !file->now.empty()   ? file->now
                            : !file->ready.empty() ? file->ready
                                                   : path,
                            "rb");
}

/// A sparse file (or a normal one where the disk has no such thing)
static bool MakeAt(const std::string& path, u64 size) {
    FileUtil::IOFile file(path, "wb");
    return file.IsOpen() &&
           (size == 0 || (file.Seek(size - 1, SEEK_SET) && file.WriteBytes("", 1) == 1)) &&
           file.Close();
}

bool MakeFile(const std::string& path, u64 size) {
    std::unique_lock lock(s_lock);
    if (s_over)
        return false;
    if (s_folder.empty())
        return MakeAt(path, size);
    std::string made = NewName();
    if (!MakeAt(made, size)) {
        Drop(made);
        return false;
    }
    const File old = Find(lock, path);
    const File file = std::make_shared<UnfinishedFile>();
    ComesAfter(file, old);
    if (old)
        Forget(old);
    file->path = path;
    s_files[Key(path)] = file;
    file->ready = made;
    Mark(file);
    file->bare = true;
    return true;
}

bool RemoveFile(const std::string& path) {
    std::unique_lock lock(s_lock);
    if (s_over)
        return false;
    if (s_folder.empty())
        return FileUtil::Delete(path);
    const File old = Find(lock, path);
    const auto file = std::make_shared<UnfinishedFile>();
    ComesAfter(file, old);
    if (old)
        Forget(old);
    if (OnDisk(path) || !file->last.empty()) {
        file->path = path;
        file->gone = true;
        Mark(file);
        s_files[Key(path)] = file;
    } else {
        Settle(file); // (it was nowhere yet: nobody has to wait for it any more)
    }
    return true;
}

bool RenameFile(const std::string& from, const std::string& to) {
    std::unique_lock lock(s_lock);
    if (s_over)
        return false;
    if (s_folder.empty())
        return FileUtil::Rename(from, to);
    // (Find lets go of the lock while it waits: both must be at rest at the same time)
    File old, file;
    do {
        old = Find(lock, to);
        file = Find(lock, from);
        const auto it = s_files.find(Key(to));
        if (it == s_files.end() ? !old : it->second == old && !old->putting)
            break;
    } while (true);
    std::error_code ec;
    if ((file ? file->gone : !OnDisk(from)) || FileUtil::IsDirectory(to) ||
        !fs::is_directory(Native(to).parent_path(), ec))
        return false;
    if (Key(from) == Key(to))
        return true;
    if (!file) {
        // The old name stays until the new one is there, and a moment longer: the program may be about to
        // write a new file under it.
        if (FileUtil::GetSize(from) > BIG) {
            if (!Replace(from, to))
                return false;
            if (old)
                Forget(old);
            return true;
        }
        std::string copy = NewName();
        if (!Copy(from, copy)) {
            Drop(copy);
            return false;
        }
        const File moved = std::make_shared<UnfinishedFile>();
        if (old) {
            moved->put = old->put;
            moved->waits_for = old->waits_for;
            moved->moved = old->moved;
            Forget(old);
        }
        moved->path = to;
        s_files[Key(to)] = moved;
        moved->ready = copy;
        Mark(moved);
        AddGone(from, moved);
        return true;
    }
    file->moved = old && old->moved;
    if (old) {
        file->put = old->put;
        if (!Waits(file))
            file->waits_for = old->waits_for;
        Forget(old);
    }
    s_files.erase(Key(from));
    file->path = to;
    s_files[Key(to)] = file;
    Mark(file);
    if (OnDisk(from))
        AddGone(from, file);
    return true;
}

bool WriteWhole(const std::string& path, const void* data, std::size_t size) {
    std::unique_lock lock(s_lock);
    if (s_over)
        return false;
    std::string made = s_folder.empty() ? path : NewName();
    FileUtil::IOFile file(made, "wb");
    const bool right = file.IsOpen() && file.WriteBytes(static_cast<const u8*>(data), size) == size && file.Close();
    if (s_folder.empty())
        return right;
    if (right && Flush(made) && Replace(made, path))
        return true;
    Drop(made);
    return false;
}

void FinishFolder(const std::string& folder) {
    std::unique_lock lock(s_lock);
    const std::string start = Key(folder) + "/";
    std::vector<std::string> paths;
    for (const auto& file : InOrder())
        if (const auto key = Key(file->path); key.starts_with(start) || key + "/" == start)
            paths.push_back(file->path);
    for (const auto& path : paths) {
        const File file = Find(lock, path);
        if (!file)
            continue;
        if (file->gone) {
            // (renamed out of this folder: its contents first)
            if (Waits(file))
                for (const auto& other : InOrder()) {
                    if (other->settled != file->waits_for)
                        continue;
                    s_changed.wait(lock, [&] { return !other->putting; });
                    if (!other->settled)
                        continue;
                    // (they are its last contents if it is written anew just now; deleted since: nobody wants them)
                    if (other->gone)
                        Settle(other);
                    else if (!other->last.empty() || !other->ready.empty())
                        Put(lock, other, true, !other->last.empty());
                }
            // (the lock was open: it may have been dealt with meanwhile)
            if (Find(lock, path) != file || Waits(file))
                continue;
            std::error_code ec;
            fs::remove(Native(path), ec);
            Forget(file);
            continue;
        }
        if (file->writers > 0 && file->changed && !file->wrong)
            Snapshot(file);
        if (!file->ready.empty())
            Put(lock, file, true);
    }
}

bool RenameFolder(const std::string& from, const std::string& to) {
    FinishFolder(from);
    FinishFolder(to);
    std::lock_guard lock(s_lock);
    std::error_code ec;
    return !s_over && fs::is_directory(Native(from), ec) && !OnDisk(to) && FileUtil::Rename(from, to);
}

void CorrectList(const std::string& folder, FileUtil::FSTEntry& list) {
    std::unique_lock lock(s_lock);
    s_changed.wait(lock, [] {
        return std::none_of(s_files.begin(), s_files.end(),
                            [](const auto& entry) { return entry.second->putting; });
    });
    const std::string start = Key(folder) + "/";
    auto& all = list.children;
    for (const auto& [key, file] : s_files) {
        if (!key.starts_with(start) || key.find('/', start.size()) != std::string::npos)
            continue;
        const auto it = std::find_if(all.begin(), all.end(), [&](const FileUtil::FSTEntry& entry) {
            return Key(folder + "/" + entry.virtualName) == key;
        });
        if (file->gone) {
            if (it != all.end())
                all.erase(it);
            continue;
        }
        const u64 size = FileUtil::GetSize(!file->now.empty()     ? file->now
                                           : !file->ready.empty() ? file->ready
                                                                  : file->path);
        if (it != all.end()) {
            it->size = size;
            continue;
        }
        FileUtil::FSTEntry entry;
        entry.isDirectory = false;
        entry.size = size;
        entry.virtualName = file->path.substr(file->path.find_last_of("/\\") + 1);
        entry.physicalName = file->path;
        all.push_back(std::move(entry));
    }
    list.size = all.size();
}

FileInWriting::FileInWriting(std::string path_) : path(std::move(path_)), seen(s_begun) {}

FileInWriting::~FileInWriting() {
    Closed();
}

bool FileInWriting::Begin(std::unique_ptr<FileUtil::IOFile>& file, bool keep) {
    std::unique_lock lock(s_lock);
    if (s_over)
        return false;
    if (unfinished) {
        const File file_now = unfinished;
        // Writing begins again after a rest: what there was in the rest is whole. (Only this waits for the disk)
        const bool rested = Now() - file_now->written >= KEPT_OPEN;
        if (rested)
            s_changed.wait(lock, [&] { return !file_now->putting; });
        if (rested && !file_now->dead && !file_now->now.empty()) {
            if (file_now->changed && !file_now->wrong && !OverOlder(file_now) && Snapshot(file_now))
                s_active = Now();
            file_now->begun = file_now->written = Now();
        }
        return !file_now->dead;
    }
    if (s_folder.empty()) {
        // (it was opened for reading so far)
        auto other = std::make_unique<FileUtil::IOFile>(path, "r+b");
        if (!other->IsOpen())
            return false;
        file = std::move(other);
        unfinished = std::make_shared<UnfinishedFile>();
        return true;
    }
    File one = Find(lock, path);
    if (one ? one->gone : !OnDisk(path))
        return false;
    if (!one)
        one = Add(path);
    const auto now = Now();
    if (one->writers == 0) {
        bool made = true;
        one->fresh = !keep || one->bare;
        if (one->bare ||
            (keep && !one->ready.empty() && Clock::now() - one->put < AT_MOST && FileUtil::GetSize(one->ready) > BIG)) {
            // (nobody needs it as it was; a big one isn't copied for each little piece)
            one->now = std::move(one->ready);
            one->ready.clear();
        } else {
            one->now = NewName();
            made = keep ? Copy(one->ready.empty() ? path : one->ready, one->now) : MakeAt(one->now, 0);
        }
        one->bare = false;
        one->begun = now;
        if (!made) {
            Drop(one->now);
            if (one->ready.empty())
                s_files.erase(Key(path));
            TellOnce(path);
            return false;
        }
        ++s_begun;
    }
    auto other = std::make_unique<FileUtil::IOFile>(one->now, "r+b");
    if (!other->IsOpen()) {
        if (one->writers == 0)
            Forget(one);
        return false;
    }
    file = std::move(other);
    one->writers++;
    one->written = s_active = now;
    unfinished = one;
    return true;
}

void FileInWriting::Written(bool right) {
    std::lock_guard lock(s_lock);
    if (!unfinished)
        return;
    unfinished->changed = true;
    unfinished->written = s_active = Now();
    if (!right && !unfinished->wrong) {
        unfinished->wrong = true;
        if (!unfinished->dead && !s_folder.empty())
            TellOnce(unfinished->path);
    }
}

void FileInWriting::Follow(std::unique_ptr<FileUtil::IOFile>& file) {
    const u64 begun = s_begun;
    if (unfinished || begun == seen)
        return;
    seen = begun;
    auto other = std::make_unique<FileUtil::IOFile>(OpenForReading(path));
    if (other->IsOpen())
        file = std::move(other);
}

void FileInWriting::Closed() {
    std::unique_lock lock(s_lock);
    const File file = std::move(unfinished);
    unfinished.reset();
    if (!file || file->dead || file->now.empty())
        return;
    s_changed.wait(lock, [&] { return !file->putting; });
    if (file->dead || --file->writers > 0)
        return;
    if (file->wrong) {
        // not all of it fitted on the disk: what was there before stays
        Drop(file->now);
        file->wrong = false;
        if (file->ready.empty()) {
            std::swap(file->ready, file->last);
            Mark(file);
        }
        if (file->ready.empty())
            s_files.erase(Key(file->path));
        return;
    }
    Drop(file->ready);
    Drop(file->last);
    file->ready = std::move(file->now);
    file->now.clear();
    Mark(file);
}

} // namespace RecompArch
