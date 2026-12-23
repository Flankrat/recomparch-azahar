// Copyright 2026 RecompArch contributors
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#pragma once

#include <array>
#include <span>
#include <string>
#include <string_view>
#include <vector>
#include "common/common_types.h"

/// Checksums, text encodings and random numbers the emulated system needs. Written for RecompArch from
/// FIPS 180-4, RFC 1321, RFC 2104 and RFC 4648, so that no encryption library is needed. There is no
/// encryption or decryption here.
namespace Common {

using Sha256Digest = std::array<u8, 32>;
using Sha1Digest = std::array<u8, 20>;
using Md5Digest = std::array<u8, 16>;

[[nodiscard]] Sha256Digest Sha256(std::span<const u8> data);
[[nodiscard]] Sha1Digest Sha1(std::span<const u8> data);
[[nodiscard]] Md5Digest Md5(std::span<const u8> data);

/// Keyed checksum of a message (RFC 2104). The key comes from the running program.
[[nodiscard]] Sha256Digest HmacSha256(std::span<const u8> key, std::span<const u8> data);

/// Base64 without line ends or padding, with the alphabet given (64 characters).
[[nodiscard]] std::string EncodeBase64(std::span<const u8> data, std::string_view alphabet);

/// Bytes of a text of hex digits. Characters that aren't hex digits are skipped.
[[nodiscard]] std::vector<u8> HexToBytes(std::string_view text);

/// Random numbers from the host's own source.
void RandomBytes(std::span<u8> out);

/// A random number from low to high, both included.
[[nodiscard]] u32 RandomU32(u32 low, u32 high);

} // namespace Common
