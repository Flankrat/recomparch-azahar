// Copyright 2026 RecompArch contributors
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#pragma once

namespace RecompArch {

/// Whether a program may use the PC's network. Not unless this is called: it then sees a console with
/// wireless switched on and no connection, and nothing here opens a socket or asks for a name.
void AllowNetwork(bool allowed);

[[nodiscard]] bool NetworkAllowed();

} // namespace RecompArch
