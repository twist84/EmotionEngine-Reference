#pragma once

#include <ee_reference/fpu_candidate.hpp>

#include <array>

namespace ee_reference
{
// Source-model arithmetic, independently expressed as integer bit
// operations. Pinned R5900-LLVM-IR 5493a60a04d8483de0f90c64d47806e4b40bc755,
// src/runtime/ee_vu_fmac_fp.h and ee_vu_scalar_fp.h. The compressor
// topology and signed-digit estimates are model observations, not a
// reconstruction of silicon or a new hardware measurement.
namespace vu_observed_fp
{
constexpr unsigned exponent(std::uint32_t word)
{
    return (word >> 23u) & 255u;
}

constexpr std::uint32_t significand(std::uint32_t word)
{
    return (word & 0x7fffffu) | 0x800000u;
}

constexpr std::uint32_t encode(std::uint32_t sign, int exp, std::uint32_t fraction)
{
    return exp > 255 ? sign | 0x7fffffffu : exp <= 0 ? sign :
        sign | (static_cast<std::uint32_t>(exp) << 23u) | (fraction & 0x7fffffu);
}

// Alignment discards all but one guard bit. Cancellation underflow
// retains a raw exponent-zero fraction; subsequent inputs flush it.
struct s_fmac_word
{
    std::uint32_t bits;
    bool overflow, underflow;
};

constexpr s_fmac_word add_word(std::uint32_t a, std::uint32_t b)
{
    const auto ea = exponent(a);
    const auto eb = exponent(b);
    const auto high = ea > eb ? ea : eb;
    const auto aligned = [high](std::uint32_t word)
    {
        const auto distance = high - exponent(word);
        const auto magnitude = exponent(word) == 0 || distance >= 25 ? 0u :
            (significand(word) << 1u) >> distance;
        const auto value = static_cast<std::int64_t>(magnitude);
        return (word >> 31u) != 0 ? -value : value;
    };
    const auto total = aligned(a) + aligned(b);
    if (total == 0)
    {
        return {a & b & 0x80000000u,false,false};
    }
    const auto sign = total < 0 ? 0x80000000u : 0u;
    auto magnitude = static_cast<std::uint64_t>(total < 0 ? -total : total);
    const auto shift = 25 - static_cast<int>(std::bit_width(magnitude));
    magnitude = shift >= 0 ? magnitude << shift : magnitude >> -shift;
    const auto exp = static_cast<int>(high) - shift;
    const auto fraction = static_cast<std::uint32_t>(magnitude >> 1u) & 0x7fffffu;
    return {exp <= 0 ? sign | fraction : encode(sign, exp, fraction),exp > 255,exp <= 0};
}

constexpr std::uint32_t add(std::uint32_t a,std::uint32_t b)
{
    return add_word(a,b).bits;
}

using s_compressed = std::array<std::uint32_t, 2>;

constexpr s_compressed compress(std::uint32_t a, std::uint32_t b, std::uint32_t c)
{
    return {a ^ b ^ c, ((a & b) | (b & c) | (c & a)) << 1u};
}

// Eight low radix-four rows suffice for the observed bit-15 correction.
// Negative digits use one's-complement partial rows plus a separate
// correction at the row's least significant position. All wires are
// modulo 2^32, and only the final correction bit affects the full product.
constexpr s_fmac_word multiply_word(std::uint32_t a, std::uint32_t b)
{
    const auto sign = (a ^ b) & 0x80000000u;
    if (exponent(a) == 0 || exponent(b) == 0)
    {
        return {sign,false,false};
    }
    const auto x = significand(a);
    const auto y = significand(b);
    constexpr std::array<int, 8> digits{0, 1, 1, 2, -2, -1, -1, 0};
    std::array<std::uint32_t, 8> row{}, correction{};
    for (unsigned i = 0; i < row.size(); ++i)
    {
        const auto digit = digits[((y << 1u) >> (2u * i)) & 7u];
        const auto position = 1u << (2u * i);
        const auto product = x * position * static_cast<std::uint32_t>(digit);
        correction[i] = digit < 0 ? position : 0u;
        row[i] = product - correction[i];
    }
    // Named groups express the observed low-product compressor wiring.
    const auto left = compress(row[1], row[2], row[3]);
    auto right = compress(row[4] & 0xfffff800u, row[5] & 0xfffff000u, row[6]);
    right[1] |= correction[6] | (row[5] & 0x800u);
    const auto a_group = compress(row[0], left[0], left[1]);
    const auto b_group = compress(row[7] | ((row[5] & 0x400u) + correction[5]),
        right[0], right[1]);
    const auto join = compress(a_group[1], b_group[0], b_group[1]);
    const auto final = compress(a_group[0], join[0], join[1]);
    const auto low = (final[0] & 0xffff8000u) +
        ((final[1] + correction[7]) & 0xffff8000u);
    const auto exact = static_cast<std::uint64_t>(x) * y;
    const auto corrected = exact - ((low ^ static_cast<std::uint32_t>(exact)) & 0x8000u);
    const auto wide = (corrected >> 47u) != 0;
    const int exp = static_cast<int>(exponent(a) + exponent(b)) - 127 + static_cast<int>(wide);
    return {encode(sign,exp,static_cast<std::uint32_t>(corrected >> (wide ? 24u : 23u))),
        exp > 255,exp <= 0};
}

constexpr std::uint32_t multiply(std::uint32_t a,std::uint32_t b)
{
    return multiply_word(a,b).bits;
}

struct s_remainder
{
    s_compressed wires;
    int digit;
};

// Signed-digit remainder estimate uses the high eight sum bits plus
// the carry wire, retaining the low sum bits. Zero-digit selection
// examines the preceding remainder. Every arithmetic wire wraps.
constexpr s_remainder iterate(s_remainder before, std::uint32_t trial)
{
    const auto digit = before.digit;
    const auto term = digit == 1 ? ~trial : digit == -1 ? trial : 0u;
    const auto next = compress(before.wires[0],
        before.wires[1] + static_cast<unsigned>(digit == 1), term);
    const auto sample = digit == 0 ? before.wires : next;
    const auto estimate = ((sample[0] & 0xff000000u) + sample[1]) |
        (sample[0] & 0x00ffffffu);
    int selected = 0;
    if (estimate >= 0x00800000u && estimate < 0x80000000u)
    {
        selected = 1;
    }
    else if (estimate >= 0x80000000u && estimate < 0xff000000u)
    {
        selected = -1;
    }
    return {{next[0] << 1u, next[1] << 1u}, selected};
}

constexpr std::uint32_t quotient(std::uint32_t a, std::uint32_t b)
{
    const auto sign = (a ^ b) & 0x80000000u;
    if (exponent(b) == 0)
    {
        return sign | 0x7fffffffu;
    }
    if (exponent(a) == 0)
    {
        return sign;
    }
    s_remainder remainder{{significand(a) * 4u, 0u}, 1};
    std::uint32_t digits = 0;
    for (unsigned i = 0; i < 25; ++i)
    {
        digits = digits * 2u + static_cast<std::uint32_t>(remainder.digit);
        remainder = iterate(remainder, significand(b) * 4u);
    }
    const bool wide = digits >= 0x1000000u;
    return encode(sign, static_cast<int>(exponent(a)) - static_cast<int>(exponent(b)) +
        126 + static_cast<int>(wide), digits >> static_cast<unsigned>(wide));
}

constexpr std::uint32_t root(std::uint32_t a)
{
    const auto exp = exponent(a);
    if (exp == 0)
    {
        return 0;
    }
    s_remainder remainder{{significand(a) << (2u - (exp & 1u)), 0u}, 1};
    std::uint32_t digits = 0;
    for (unsigned bit = 25; bit != 0; --bit)
    {
        const auto delta = static_cast<std::uint32_t>(remainder.digit) << (bit - 1u);
        const auto trial = digits + delta;
        digits += delta * 2u;
        remainder = iterate(remainder, trial);
    }
    return (((exp + 127u) / 2u) << 23u) | ((digits >> 2u) & 0x7fffffu);
}
}
}
