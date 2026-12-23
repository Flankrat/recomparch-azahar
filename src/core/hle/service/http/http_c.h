// Copyright 2014-2026 Citra Emulator Project / Azahar Emulator Project
// Copyright 2026 RecompArch contributors
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.
// Changed for RecompArch, December 2026: written anew: web access answers "not supported".

#pragma once

namespace Core {
class System;
}

/// Web access isn't supported in this copy.
namespace Service::HTTP {

void InstallInterfaces(Core::System& system);

} // namespace Service::HTTP
