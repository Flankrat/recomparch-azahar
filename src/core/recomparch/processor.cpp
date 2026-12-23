// Copyright 2026 RecompArch contributors
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#include <utility>
#include "core/arm/fastinterp/fastinterp.h"
#include "core/recomparch/processor.h"

namespace RecompArch {

namespace {
ProcessorFactory s_factory;
}

void SetProcessorFactory(ProcessorFactory factory) {
    s_factory = std::move(factory);
}

std::shared_ptr<Core::ARM_Interface> MakeProcessor(Core::System& system, Memory::MemorySystem& memory,
                                                   u32 id, std::shared_ptr<Core::Timing::Timer> timer) {
    if (s_factory) {
        return s_factory(system, memory, id, std::move(timer));
    }
    return std::make_shared<Core::FastInterp::ARM_FastInterp>(system, memory, id, std::move(timer));
}

} // namespace RecompArch
