// Copyright 2019 Citra Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.
// Changed for RecompArch, December 2026: the stand-in for a microphone is made-up noise instead of bytes out of a recording.

#include <array>
#include "audio_core/input.h"
#include "audio_core/static_input.h"

namespace AudioCore {

// Quiet noise around the middle, made up for RecompArch (signed values for 16 bits, low byte first).
constexpr std::array<u8, 16> NOISE_SAMPLE_8_BIT = {0x80, 0x81, 0x7F, 0x80, 0x82, 0x80, 0x7E, 0x7F,
                                                   0x81, 0x80, 0x80, 0x7F, 0x81, 0x82, 0x7F, 0x80};

constexpr std::array<u8, 32> NOISE_SAMPLE_16_BIT = [] {
    constexpr std::array<s16, 16> levels{12, -7, 31, -24, 5, 18, -35, 9, -14, 27, -3, -29, 22, 1, -11, 16};
    std::array<u8, 32> bytes{};
    for (std::size_t i = 0; i < levels.size(); i++) {
        bytes[i * 2] = static_cast<u8>(levels[i] & 0xFF);
        bytes[i * 2 + 1] = static_cast<u8>((levels[i] >> 8) & 0xFF);
    }
    return bytes;
}();

StaticInput::StaticInput()
    : CACHE_8_BIT{NOISE_SAMPLE_8_BIT.begin(), NOISE_SAMPLE_8_BIT.end()},
      CACHE_16_BIT{NOISE_SAMPLE_16_BIT.begin(), NOISE_SAMPLE_16_BIT.end()} {}

} // namespace AudioCore
