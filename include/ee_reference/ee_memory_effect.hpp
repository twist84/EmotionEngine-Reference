#pragma once

#include <ee_reference/ee_encoding_audit.hpp>
#include <ee_reference/integer_candidate.hpp>

#include <expected>

namespace ee_reference
{
enum class e_integer_memory_error { unsupported, alignment };

struct s_integer_memory_effect
{
    s_ee_memory_address address;
    std::uint32_t window_base;
    bool store;
    std::uint16_t memory_mask, gpr_write_mask, gpr_store_source_mask;
    std::optional<s_integer_gpr> destination;
    std::array<std::uint8_t,16> store_bytes;
};

// Little-endian numerical projection after a successful data access.
// memory[i] is the caller-supplied byte at window_base+i. Only selected
// bytes contribute to the result. No physical bus, translation, cache,
// exception delivery or instruction retirement is simulated.
constexpr std::expected<s_integer_memory_effect, e_integer_memory_error>
specified_integer_memory_effect(std::uint32_t word, std::uint32_t base_low32,
    s_integer_gpr rt, const std::array<std::uint8_t,16>& memory)
{
    using error = e_integer_memory_error;
    const auto address = specified_integer_memory_address(word, base_low32);
    if (!address)
    {
        return std::unexpected(error::unsupported);
    }
    if (address->alignment_fault)
    {
        return std::unexpected(error::alignment);
    }
    unsigned width = 0u;
    bool store = false, left = false, right = false, sign = false;
    switch (word >> 26u)
    {
        case 32u: width = 1u; sign = true; break;
        case 36u: width = 1u; break;
        case 33u: width = 2u; sign = true; break;
        case 37u: width = 2u; break;
        case 35u: width = 4u; sign = true; break;
        case 39u: width = 4u; break;
        case 55u: width = 8u; break;
        case 30u: width = 16u; break;
        case 34u: width = 4u; left = true; break;
        case 38u: width = 4u; right = true; break;
        case 26u: width = 8u; left = true; break;
        case 27u: width = 8u; right = true; break;
        case 40u: width = 1u; store = true; break;
        case 41u: width = 2u; store = true; break;
        case 43u: width = 4u; store = true; break;
        case 63u: width = 8u; store = true; break;
        case 31u: width = 16u; store = true; break;
        case 42u: width = 4u; store = true; left = true; break;
        case 46u: width = 4u; store = true; right = true; break;
        case 44u: width = 8u; store = true; left = true; break;
        case 45u: width = 8u; store = true; right = true; break;
        default: return std::unexpected(error::unsupported);
    }
    const auto zero = ((word >> 16u) & 31u) == 0u;
    if (zero)
    {
        rt = {};
    }
    const auto offset = address->translation_address & 15u;
    const auto lane = offset % width;
    const auto start = left ? offset - lane : offset;
    const auto count = left ? lane + 1u : right ? width - lane : width;
    const auto reg_start = left ? width - count : 0u;
    s_integer_memory_effect result{*address, address->translation_address & ~15u,
        store, 0u, 0u, 0u, {}, {}};
    const auto byte_at = [&](unsigned i)
    {
        return static_cast<std::uint8_t>(rt[i / 8u] >> ((i % 8u) * 8u));
    };
    const auto set_byte = [&](unsigned i, std::uint8_t value)
    {
        const auto shift = (i % 8u) * 8u;
        auto& limb = rt[i / 8u];
        limb = (limb & ~(std::uint64_t{255u} << shift)) | (std::uint64_t{value} << shift);
        result.gpr_write_mask |= static_cast<std::uint16_t>(1u << i);
    };
    for (unsigned i = 0u; i < count; ++i)
    {
        const auto m = start + i, g = reg_start + i;
        result.memory_mask |= static_cast<std::uint16_t>(1u << m);
        if (store)
        {
            result.store_bytes[m] = byte_at(g);
            if (!zero)
            {
                result.gpr_store_source_mask |= static_cast<std::uint16_t>(1u << g);
            }
        }
        else
        {
            set_byte(g, memory[m]);
        }
    }
    if (!store)
    {
        const bool merge = left || right;
        const bool extend_word_merge = merge && width == 4u && (left || lane == 0u);
        if ((!merge && width < 8u) || extend_word_merge)
        {
            const auto fill = (sign || extend_word_merge) && (byte_at(width - 1u) & 128u) != 0u ? 255u : 0u;
            for (unsigned i = width; i < 8u; ++i)
            {
                set_byte(i, static_cast<std::uint8_t>(fill));
            }
        }
        if (zero)
        {
            result.gpr_write_mask = 0u;
        }
        else
        {
            result.destination = rt;
        }
    }
    return result;
}
}
