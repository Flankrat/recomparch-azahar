// Copyright 2026 RecompArch contributors
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#pragma once

#include "common/common_types.h"

// Names for the registers the processor interface and the kernel use. Written for RecompArch from the ARM
// Architecture Reference Manual; it stands in for Azahar's skyeye_common headers, which aren't in this copy.

enum VFPSystemRegister {
    VFP_FPSID,
    VFP_FPSCR,
    VFP_FPEXC,

    VFP_SYSTEM_REGISTER_COUNT
};

/// The two thread registers of the system control processor a user program can see.
enum CP15Register {
    CP15_THREAD_UPRW, ///< c13, c0, 2: may be read and written by the program
    CP15_THREAD_URO,  ///< c13, c0, 3: may be read by the program, holds the address of its thread's own data

    CP15_REGISTER_COUNT
};

/// Bits of FPSCR.
enum : u32 {
    FPSCR_IXC = 1U << 4,             ///< an inexact result happened
    FPSCR_ROUND_TOZERO = 3U << 22,   ///< rounding mode "towards zero"
    FPSCR_FLUSH_TO_ZERO = 1U << 24,  ///< denormals count as zero
    FPSCR_DEFAULT_NAN = 1U << 25,    ///< every NaN result is the default one
};

/// Mode bits of CPSR for a user program.
enum : u32 { USER32MODE = 0x10 };
