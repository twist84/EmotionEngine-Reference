#pragma once

#include <ee_reference/integer_candidate.hpp>

#include <optional>

namespace ee_reference
{
// EE-ISA v6.0 pp.152-153: semantic bit count, not the raw saved SA
// representation. GPR zero ignores the caller's supplied value.
constexpr std::optional<unsigned> specified_sa_setup_bits(
    std::uint32_t word, std::uint64_t source_low)
{
    const auto selector = word & 0xfc1f0000u;
    if (selector != 0x04180000u && selector != 0x04190000u)
    {
        return {};
    }
    const auto source = ((word >> 21u) & 31u) == 0u ? 0u : static_cast<unsigned>(source_low & 15u);
    const auto bits = selector == 0x04180000u ? 3u : 4u;
    return ((source ^ word) & (127u >> bits)) << bits;
}

// EE-ISA v6.0 p.286: low 128 bits of (rs:rt) >> semantic_bits.
// Only counts obtainable through MTSAB/MTSAH are accepted. This is a
// numerical projection; no SA encoding, scheduling, or retirement implied.
constexpr std::optional<s_integer_gpr> specified_qfsrv_value(
    s_integer_gpr rs, s_integer_gpr rt, unsigned semantic_bits)
{
    if (semantic_bits > 120u || semantic_bits % 8u != 0u)
    {
        return {};
    }
    const std::array limbs{rt[0], rt[1], rs[0], rs[1]};
    const auto whole = semantic_bits / 64u;
    const auto remainder = semantic_bits % 64u;
    s_integer_gpr result{};
    for (unsigned i = 0u; i < 2u; ++i)
    {
        result[i] = limbs[i + whole] >> remainder;
        if (remainder != 0u)
        {
            result[i] |= limbs[i + whole + 1u] << (64u - remainder);
        }
    }
    return result;
}
}
