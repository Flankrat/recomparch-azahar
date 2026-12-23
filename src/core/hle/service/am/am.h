// Copyright 2014-2026 Citra Emulator Project / Azahar Emulator Project
// Copyright 2026 RecompArch contributors
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.
// Changed for RecompArch, December 2026: written anew: a small title manager with nothing installed.

#pragma once

#include <memory>
#include <span>
#include <string>
#include <vector>
#include "common/common_types.h"
#include "common/file_util.h"
#include "core/hle/result.h"
#include "core/hle/service/fs/archive.h"
#include "core/hle/service/service.h"

namespace Core {
class System;
}

/// The title manager. It knows only the running program (as the inserted game card) and answers "nothing installed" to
/// every question about anything else. Installing isn't supported in this copy.
namespace Service::AM {

struct TitleInfo {
    u64_le tid;
    u64_le size;
    u16_le version;
    u16_le unused;
    u32_le type;
};
static_assert(sizeof(TitleInfo) == 0x18, "Title info structure size is wrong");

/// Where the file of a title would be. Only the game card has one; for other media the answer is empty.
std::string GetTitleContentPath(FS::MediaType media_type, u64 tid, std::size_t index = 0,
                                bool update = false);

/// The opened file of an installed title. Nothing is installed, so it is always a closed file.
std::unique_ptr<FileUtil::IOFileBase> GetTitleContent(FS::MediaType media_type, u64 tid,
                                                      std::size_t index = 0, bool update = false);

/// The medium a title of this number would be on.
FS::MediaType GetTitleMediaType(u64 title_id);

/// The number of the update that belongs to a program.
u64 GetTitleUpdateId(u64 title_id);

Result GetTitleInfoFromList(Core::System& system, std::span<const u64> title_id_list,
                            FS::MediaType media_type, std::vector<TitleInfo>& title_info_out);

void InstallInterfaces(Core::System& system);

} // namespace Service::AM
