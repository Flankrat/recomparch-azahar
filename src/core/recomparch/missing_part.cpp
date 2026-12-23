// Copyright 2026 RecompArch contributors
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#include <utility>
#include "common/logging/log.h"
#include "core/recomparch/missing_part.h"

namespace RecompArch {

static MissingPartHandler& Handler() {
    static MissingPartHandler handler;
    return handler;
}

void SetMissingPartHandler(MissingPartHandler handler) {
    Handler() = std::move(handler);
}

void TellMissingPart(const MissingPart& part) {
    LOG_WARNING(Service_APT, "not there: applet {:03X}, title {:016X}", part.applet_id, part.title_id);
    if (Handler()) {
        Handler()(part);
    }
}

} // namespace RecompArch
