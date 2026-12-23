// Copyright 2026 RecompArch contributors
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#include <atomic>
#include "core/recomparch/network_access.h"

namespace RecompArch {

static std::atomic<bool> s_allowed{false};

void AllowNetwork(bool allowed) {
    s_allowed = allowed;
}

bool NetworkAllowed() {
    return s_allowed;
}

} // namespace RecompArch
