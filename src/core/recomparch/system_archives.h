// Copyright 2026 RecompArch contributors
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#pragma once

#include <functional>
#include <vector>
#include "common/common_types.h"

namespace RecompArch {

/// Gives the content (a RomFS) of one of the console's shared archives: fonts, country names, word list, Mii
/// parts. This copy of Azahar holds none of them. An empty answer means "there is none", and the program sees
/// "not found".
using SystemArchiveProvider = std::function<std::vector<u8>(u64 title_id)>;

/// Sets who answers. RecompArch gives free replacements here; without a call nothing is there.
void SetSystemArchiveProvider(SystemArchiveProvider provider);

[[nodiscard]] std::vector<u8> GetSystemArchive(u64 title_id);

} // namespace RecompArch
