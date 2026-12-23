// Copyright 2014-2026 Citra Emulator Project / Azahar Emulator Project
// Copyright 2026 RecompArch contributors
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.
// Changed for RecompArch, December 2026: written anew: encrypted connections answer "not supported".

#pragma once

namespace Core {
class System;
}

/// Encrypted connections: "not supported", but for the random numbers programs ask it for.
namespace Service::SSL {

void InstallInterfaces(Core::System& system);

} // namespace Service::SSL
