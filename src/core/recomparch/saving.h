// Copyright 2026 RecompArch contributors
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#pragma once

#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include "common/common_types.h"

namespace FileUtil {
class IOFile;
struct FSTEntry;
} // namespace FileUtil

/// What a program writes to the memory card or into its save is never open half-written under its own name. While a
/// file is written, the bytes go to another file in a folder of ours. When the program has closed it, that one takes
/// the old one's place in a single step. So the old or the new file is there, whole, if the power goes at any moment.
/// The program itself sees its files as it has left them. All paths here are paths of the PC.
///
/// - A finished file goes to its place when the program has changed nothing for 300 ms, so that the files of one save go
///   together, and a program that saves again and again doesn't wait for the disk each time; at the latest after a second.
/// - A deleted file is deleted a second later, if the program hasn't made it anew. A new file that nothing is written
///   into waits as long. Both are the first half of a save, perhaps.
/// - A file that stays open is put in its place every three seconds, once it has been written to for three seconds (a new
///   one: ten) without a rest as long as that. When writing begins again after such a rest, the file is put in its place
///   as it was in the rest. And it is 30 seconds after the last writing. So a program that hangs in the middle of a save
///   leaves the old one alone for that long.
/// - A file that was begun from nothing over an older one only gets its place without being closed 30 seconds after the last
///   writing, if it is at least as long as the old one, and never any more when the player has stopped the program.
/// - A renamed file keeps its old name on the disk until it has got the new one, and no longer, also when the player has
///   stopped the program.
///
/// Times in which the program could have done something are the console's (ConsoleTime): they stand still in a pause and
/// are longer on a slow computer.
///
/// Without StartSaves all this is switched off, and files are written where they are.
namespace RecompArch {

/// folder: for the unfinished files, on the same disk as the saves; what a run before has left there is deleted.
/// trouble: called (from any thread) with a sentence for the player when a save can't be written.
void StartSaves(const std::string& folder, std::function<void(const std::string&)> trouble);

/// When the program doesn't run any more, before the console is switched off. stopped: the player ended it, or it
/// crashed (else it ended by itself, and everything is as it wanted it). What is finished goes to its place; what a stopped program had
/// only begun is thrown away. Whatever is written later doesn't count.
void EndSaves(bool stopped);

/// How long the console has run, now and then; from the first call after StartSaves on it is the console's time that
/// counts, before that the computer's. A smaller number than the last one: the console has started again.
void ConsoleTime(std::chrono::microseconds time);

/// Whether the program is in the middle of a file
[[nodiscard]] bool IsSaving();
/// Whether the console may be switched off now that the player wants it since `waited`: not in the middle of a file, for
/// less than two seconds, and not between the files of one save, that is until 400 ms after the last change, for 1.2 s at
/// most (a program that saves all the time stops between two files then). Together with EndSaves it is two seconds, also
/// when a save can't be put in its place. Only to be asked once the player has stopped the program
[[nodiscard]] bool MayStop(std::chrono::steady_clock::duration waited);

enum class FileState { OnDisk, Gone, Unfinished };
/// Gone: the program has deleted it, although it may still be there. OnDisk: as the disk says, there or not.
[[nodiscard]] FileState LookAtFile(const std::string& path);
/// The file as the program has left it, for reading
[[nodiscard]] FileUtil::IOFile OpenForReading(const std::string& path);

bool MakeFile(const std::string& path, u64 size);
bool RemoveFile(const std::string& path);
bool RenameFile(const std::string& from, const std::string& to);
/// A small file that is written in one go, at once
bool WriteWhole(const std::string& path, const void* data, std::size_t size);
/// Before something is done to a whole folder: everything in it, and a file of its own name, takes its place now
void FinishFolder(const std::string& folder);
/// Never onto a file (Windows would replace it)
bool RenameFolder(const std::string& from, const std::string& to);
/// A folder's list as the program must see it
void CorrectList(const std::string& folder, FileUtil::FSTEntry& list);

struct UnfinishedFile;

/// One opening of a file by the program (FileSys::DiskFile has one)
class FileInWriting {
public:
    explicit FileInWriting(std::string path);
    FileInWriting(const FileInWriting&) = delete;
    FileInWriting& operator=(const FileInWriting&) = delete;
    ~FileInWriting();

    /// Before each change: from the first one on, file is another file, that may be written to. keep: with what is in
    /// it so far. False: it can't be made (the disk is full), or the program has deleted the file.
    bool Begin(std::unique_ptr<FileUtil::IOFile>& file, bool keep);
    /// After each change; right: whether all of it was written
    void Written(bool right);
    /// Before each reading: another opening may have written to the file since
    void Follow(std::unique_ptr<FileUtil::IOFile>& file);
    /// After the file was closed
    void Closed();

private:
    std::string path;
    std::shared_ptr<UnfinishedFile> unfinished;
    u64 seen;
};

} // namespace RecompArch
