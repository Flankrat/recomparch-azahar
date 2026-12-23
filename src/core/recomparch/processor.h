// Copyright 2026 RecompArch contributors
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#pragma once

#include <functional>
#include <memory>
#include "common/common_types.h"
#include "core/arm/arm_interface.h"

namespace Core {
class System;
}
namespace Memory {
class MemorySystem;
}

namespace RecompArch {

/// Makes the processor cores of a console that is starting. RecompArch gives one whose cores run the
/// program's compiled code; without it every core is Azahar's interpreter.
using ProcessorFactory = std::function<std::shared_ptr<Core::ARM_Interface>(
    Core::System& system, Memory::MemorySystem& memory, u32 id,
    std::shared_ptr<Core::Timing::Timer> timer)>;

/// Set it before System::Load. Not from another thread while a console starts.
void SetProcessorFactory(ProcessorFactory factory);

std::shared_ptr<Core::ARM_Interface> MakeProcessor(Core::System& system, Memory::MemorySystem& memory,
                                                   u32 id, std::shared_ptr<Core::Timing::Timer> timer);

} // namespace RecompArch
