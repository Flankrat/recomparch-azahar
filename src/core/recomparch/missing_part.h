// Copyright 2026 RecompArch contributors
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#pragma once

#include <functional>
#include "common/common_types.h"

namespace RecompArch {

/// A program asked for a part of the console that this copy of Azahar doesn't have. The console switches off.
struct MissingPart {
    u32 applet_id; ///< One of the console's own programs. Or 0:
    u64 title_id;  ///< another title, which the caller wanted to be replaced by.
};
using MissingPartHandler = std::function<void(const MissingPart&)>;

/// Sets who hears of it. Called on the console's thread.
void SetMissingPartHandler(MissingPartHandler handler);

void TellMissingPart(const MissingPart& part);

} // namespace RecompArch
