// Copyright 2026 RecompArch contributors
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#include <utility>
#include "core/recomparch/system_archives.h"

namespace RecompArch {

static SystemArchiveProvider& Provider() {
    static SystemArchiveProvider provider;
    return provider;
}

void SetSystemArchiveProvider(SystemArchiveProvider provider) {
    Provider() = std::move(provider);
}

std::vector<u8> GetSystemArchive(u64 title_id) {
    return Provider() ? Provider()(title_id) : std::vector<u8>{};
}

} // namespace RecompArch
