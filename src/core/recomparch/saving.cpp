// Copyright 2026 RecompArch contributors
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#include <atomic>
#include <chrono>
#include "core/recomparch/saving.h"

namespace RecompArch {

using Clock = std::chrono::steady_clock;
static std::atomic<int> s_open{0};
static std::atomic<bool> s_begun{false};
static std::atomic<Clock::rep> s_last{0};

static void Now() {
    s_last = Clock::now().time_since_epoch().count();
}

bool IsSaving() {
    return (s_open > 0 || s_begun) &&
           Clock::now().time_since_epoch() - Clock::duration(s_last) < std::chrono::milliseconds(300);
}

FileInWriting::FileInWriting(bool writing) : open(writing) {
    if (open) {
        ++s_open;
        Now();
    }
}

FileInWriting::~FileInWriting() {
    Closed();
}

void FileInWriting::Written() const {
    Now();
}

void FileInWriting::Closed() {
    if (open) {
        open = false;
        s_begun = false;
        --s_open;
    }
}

void SaveBegun() {
    Now();
    s_begun = true;
}

void SaveEnded() {
    s_begun = false;
}

} // namespace RecompArch
