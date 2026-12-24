// Copyright 2026 RecompArch contributors
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#pragma once

namespace RecompArch {

/// Whether a program is in the middle of saving: it has a file open for writing, or has just made or
/// deleted one and not written another since. Who switches the console off waits for "no", so that no
/// save is cut short. After 300 ms without a write it is "no" in any case: some programs keep a file open.
[[nodiscard]] bool IsSaving();

/// A file that is open for writing, from its opening to its closing (FileSys::DiskFile has one)
class FileInWriting {
public:
    explicit FileInWriting(bool writing);
    FileInWriting(const FileInWriting&) = delete;
    FileInWriting& operator=(const FileInWriting&) = delete;
    ~FileInWriting();
    void Written() const;
    void Closed();

private:
    bool open;
};

/// A file was made empty or deleted: the first half of a save, perhaps
void SaveBegun();
/// A file has got its final name: the end of one
void SaveEnded();

} // namespace RecompArch
