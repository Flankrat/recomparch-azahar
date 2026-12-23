// Copyright 2026 RecompArch contributors
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <random>
#include "common/digest.h"

namespace Common {
namespace {

/// Splits a message into blocks of 64 bytes with the padding all three checksums share: a 1 bit, zeros and
/// the length in bits (most significant byte first for SHA, last for MD5).
template <typename Function>
void ForEachBlock(std::span<const u8> data, bool big_endian_length, Function&& fn) {
    const std::size_t whole = data.size() / 64 * 64;
    for (std::size_t i = 0; i < whole; i += 64) {
        fn(data.data() + i);
    }
    std::array<u8, 128> tail{};
    const std::size_t rest = data.size() - whole;
    std::copy_n(data.begin() + whole, rest, tail.begin());
    tail[rest] = 0x80;
    const std::size_t size = rest < 56 ? 64 : 128;
    const u64 bits = static_cast<u64>(data.size()) * 8;
    for (std::size_t i = 0; i < 8; i++) {
        tail[size - 1 - i] = static_cast<u8>(bits >> (big_endian_length ? i * 8 : 56 - i * 8));
    }
    for (std::size_t i = 0; i < size; i += 64) {
        fn(tail.data() + i);
    }
}

constexpr u32 ReadBig(const u8* p) {
    return u32{p[0]} << 24 | u32{p[1]} << 16 | u32{p[2]} << 8 | u32{p[3]};
}

constexpr u32 ReadLittle(const u8* p) {
    return u32{p[3]} << 24 | u32{p[2]} << 16 | u32{p[1]} << 8 | u32{p[0]};
}

/// The first 32 bits after the point of the square or cube root of n, found by bisection on whole numbers.
u32 RootFraction(u32 n, bool cube) {
    // Largest r with r^2 <= n * 2^64 or r^3 <= n * 2^96, in numbers of 32-bit digits.
    using Wide = std::array<u32, 6>;
    const auto multiply = [](const Wide& a, u64 b) {
        Wide low{}, high{};
        for (const bool upper : {false, true}) {
            const u64 factor = upper ? b >> 32 : b & 0xFFFFFFFF;
            u64 carry = 0;
            Wide& out = upper ? high : low;
            for (std::size_t i = 0; i < a.size(); i++) {
                carry += a[i] * factor;
                out[i] = static_cast<u32>(carry);
                carry >>= 32;
            }
        }
        u64 carry = 0;
        for (std::size_t i = 0; i < a.size(); i++) {
            carry += u64{low[i]} + (i > 0 ? high[i - 1] : 0);
            low[i] = static_cast<u32>(carry);
            carry >>= 32;
        }
        return low;
    };
    Wide target{};
    target[cube ? 3 : 2] = n;
    u64 root = 0;
    for (int bit = 36; bit >= 0; bit--) {
        const u64 next = root | u64{1} << bit;
        Wide power = multiply(multiply(Wide{1}, next), next);
        if (cube) {
            power = multiply(power, next);
        }
        bool fits = true;
        for (std::size_t i = power.size(); i-- > 0;) {
            if (power[i] != target[i]) {
                fits = power[i] < target[i];
                break;
            }
        }
        if (fits) {
            root = next;
        }
    }
    return static_cast<u32>(root);
}

/// FIPS 180-4 defines SHA-256's numbers as the first bits of the roots of the first primes, so they are
/// worked out once instead of being written down.
template <std::size_t count, bool cube>
std::array<u32, count> PrimeRoots() {
    std::array<u32, count> out{};
    std::size_t found = 0;
    for (u32 n = 2; found < count; n++) {
        bool prime = true;
        for (u32 d = 2; d * d <= n; d++) {
            prime = prime && n % d != 0;
        }
        if (prime) {
            out[found++] = RootFraction(n, cube);
        }
    }
    return out;
}

} // Anonymous namespace

Sha256Digest Sha256(std::span<const u8> data) {
    static const std::array<u32, 8> sha256_start = PrimeRoots<8, false>();
    static const std::array<u32, 64> sha256_round = PrimeRoots<64, true>();
    std::array<u32, 8> h = sha256_start;
    ForEachBlock(data, true, [&h](const u8* block) {
        std::array<u32, 64> w;
        for (std::size_t i = 0; i < 16; i++) {
            w[i] = ReadBig(block + i * 4);
        }
        for (std::size_t i = 16; i < 64; i++) {
            const u32 s0 = std::rotr(w[i - 15], 7) ^ std::rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            const u32 s1 = std::rotr(w[i - 2], 17) ^ std::rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        auto v = h;
        for (std::size_t i = 0; i < 64; i++) {
            const u32 s1 = std::rotr(v[4], 6) ^ std::rotr(v[4], 11) ^ std::rotr(v[4], 25);
            const u32 choice = (v[4] & v[5]) ^ (~v[4] & v[6]);
            const u32 t1 = v[7] + s1 + choice + sha256_round[i] + w[i];
            const u32 s0 = std::rotr(v[0], 2) ^ std::rotr(v[0], 13) ^ std::rotr(v[0], 22);
            const u32 majority = (v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]);
            v = {t1 + s0 + majority, v[0], v[1], v[2], v[3] + t1, v[4], v[5], v[6]};
        }
        for (std::size_t i = 0; i < 8; i++) {
            h[i] += v[i];
        }
    });
    Sha256Digest out;
    for (std::size_t i = 0; i < out.size(); i++) {
        out[i] = static_cast<u8>(h[i / 4] >> (24 - i % 4 * 8));
    }
    return out;
}

Sha1Digest Sha1(std::span<const u8> data) {
    std::array<u32, 5> h{0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
    ForEachBlock(data, true, [&h](const u8* block) {
        std::array<u32, 80> w;
        for (std::size_t i = 0; i < 16; i++) {
            w[i] = ReadBig(block + i * 4);
        }
        for (std::size_t i = 16; i < 80; i++) {
            w[i] = std::rotl(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        }
        auto [a, b, c, d, e] = h;
        for (std::size_t i = 0; i < 80; i++) {
            u32 f, k;
            if (i < 20) {
                f = (b & c) | (~b & d);
                k = 0x5A827999;
            } else if (i < 40) {
                f = b ^ c ^ d;
                k = 0x6ED9EBA1;
            } else if (i < 60) {
                f = (b & c) | (b & d) | (c & d);
                k = 0x8F1BBCDC;
            } else {
                f = b ^ c ^ d;
                k = 0xCA62C1D6;
            }
            const u32 next = std::rotl(a, 5) + f + e + k + w[i];
            e = d;
            d = c;
            c = std::rotl(b, 30);
            b = a;
            a = next;
        }
        h[0] += a;
        h[1] += b;
        h[2] += c;
        h[3] += d;
        h[4] += e;
    });
    Sha1Digest out;
    for (std::size_t i = 0; i < out.size(); i++) {
        out[i] = static_cast<u8>(h[i / 4] >> (24 - i % 4 * 8));
    }
    return out;
}

Md5Digest Md5(std::span<const u8> data) {
    // RFC 1321: the numbers are 2^32 * abs(sin(i)), i in radians.
    static const auto table = [] {
        std::array<u32, 64> out;
        for (std::size_t i = 0; i < out.size(); i++) {
            out[i] = static_cast<u32>(std::floor(std::abs(std::sin(double(i + 1))) * 4294967296.0));
        }
        return out;
    }();
    static constexpr std::array<std::array<int, 4>, 4> shifts{{
        {7, 12, 17, 22},
        {5, 9, 14, 20},
        {4, 11, 16, 23},
        {6, 10, 15, 21},
    }};
    std::array<u32, 4> h{0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476};
    ForEachBlock(data, false, [&h](const u8* block) {
        auto [a, b, c, d] = h;
        for (std::size_t i = 0; i < 64; i++) {
            u32 f;
            std::size_t g;
            switch (i / 16) {
            case 0:
                f = (b & c) | (~b & d);
                g = i;
                break;
            case 1:
                f = (d & b) | (~d & c);
                g = (5 * i + 1) % 16;
                break;
            case 2:
                f = b ^ c ^ d;
                g = (3 * i + 5) % 16;
                break;
            default:
                f = c ^ (b | ~d);
                g = 7 * i % 16;
                break;
            }
            const u32 sum = a + f + table[i] + ReadLittle(block + g * 4);
            a = d;
            d = c;
            c = b;
            b += std::rotl(sum, shifts[i / 16][i % 4]);
        }
        h[0] += a;
        h[1] += b;
        h[2] += c;
        h[3] += d;
    });
    Md5Digest out;
    for (std::size_t i = 0; i < out.size(); i++) {
        out[i] = static_cast<u8>(h[i / 4] >> (i % 4 * 8));
    }
    return out;
}

Sha256Digest HmacSha256(std::span<const u8> key, std::span<const u8> data) {
    std::array<u8, 64> block{};
    if (key.size() > block.size()) {
        const auto short_key = Sha256(key);
        std::copy(short_key.begin(), short_key.end(), block.begin());
    } else {
        std::copy(key.begin(), key.end(), block.begin());
    }
    std::vector<u8> inner(block.size() + data.size());
    std::vector<u8> outer(block.size() + sizeof(Sha256Digest));
    for (std::size_t i = 0; i < block.size(); i++) {
        inner[i] = block[i] ^ 0x36;
        outer[i] = block[i] ^ 0x5C;
    }
    std::copy(data.begin(), data.end(), inner.begin() + block.size());
    const auto digest = Sha256(inner);
    std::copy(digest.begin(), digest.end(), outer.begin() + block.size());
    return Sha256(outer);
}

std::string EncodeBase64(std::span<const u8> data, std::string_view alphabet) {
    std::string out;
    u32 bits = 0;
    int count = 0;
    for (const u8 value : data) {
        bits = bits << 8 | value;
        count += 8;
        while (count >= 6) {
            count -= 6;
            out += alphabet[bits >> count & 0x3F];
        }
    }
    if (count > 0) {
        out += alphabet[bits << (6 - count) & 0x3F];
    }
    return out;
}

std::vector<u8> HexToBytes(std::string_view text) {
    std::vector<u8> out;
    int digits = 0;
    u8 value = 0;
    for (const char c : text) {
        int digit;
        if (c >= '0' && c <= '9') {
            digit = c - '0';
        } else if (c >= 'a' && c <= 'f') {
            digit = c - 'a' + 10;
        } else if (c >= 'A' && c <= 'F') {
            digit = c - 'A' + 10;
        } else {
            continue;
        }
        value = static_cast<u8>(value << 4 | digit);
        if (++digits % 2 == 0) {
            out.push_back(value);
        }
    }
    return out;
}

void RandomBytes(std::span<u8> out) {
    std::random_device device;
    std::uniform_int_distribution<u32> byte(0, 0xFF);
    std::generate(out.begin(), out.end(), [&] { return static_cast<u8>(byte(device)); });
}

u32 RandomU32(u32 low, u32 high) {
    std::random_device device;
    return std::uniform_int_distribution<u32>(low, high)(device);
}

} // namespace Common
