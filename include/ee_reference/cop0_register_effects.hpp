#pragma once

#include <cstdint>
#include <optional>

namespace ee_reference
{
struct s_cop0_selected_registers
{
    std::uint32_t context{}, wired{}, random{}, count{}, compare{}, cause{}, config{};
    constexpr bool operator==(const s_cop0_selected_registers&) const = default;
};

enum class e_cop0_register_write_status { projected, read_only, unspecified, unsupported };

struct s_cop0_register_write
{
    e_cop0_register_write_status status;
    s_cop0_selected_registers state;
};

// EE-CORE v6.0 pp.66,68,70,72,75,78. Selected ordinary writes
// only. Read-only fields retain their old values and named fixed-zero
// fields normalize to zero; not a verdict on arbitrary reserved writes.
// Caller supplies the architectural observation boundary.
constexpr s_cop0_register_write project_cop0_selected_write(
    s_cop0_selected_registers state, unsigned index, std::uint32_t value)
{
    using result = e_cop0_register_write_status;
    switch (index)
    {
    case 1u:
    case 13u:
        return {result::read_only,state};
    case 4u:
        state.context = (value & 0xff800000u) | (state.context & 0x007ffff0u);
        break;
    case 6u:
        if (value > 47u)
        {
            return {result::unspecified,state};
        }
        state.wired = value;
        state.random = 47u;
        break;
    case 9u:
        state.count = value;
        break;
    case 11u:
        state.compare = value;
        state.cause &= ~0x8000u;
        break;
    case 16u:
        {
            const auto k0 = value & 7u;
            if (k0 != 0u && k0 != 2u && k0 != 3u && k0 != 7u)
            {
                return {result::unspecified,state};
            }
            constexpr std::uint32_t writable = 0x00073007u;
            constexpr std::uint32_t hardware = 0x70000fc0u;
            state.config = (state.config & hardware) | (value & writable);
        }
        break;
    default:
        return {result::unsupported,state};
    }
    return {result::projected,state};
}

struct s_cop0_count_advance
{
    std::uint32_t count, cause;
    bool reached_compare;
};

// Project caller-supplied CPU clock edges, not retired instructions.
// Match only on a positive increment; an equal starting count needs a
// full 32-bit wrap to match again. Pending IP7 persists until explicit
// acknowledgement. No instruction write/clock coincidence or delivery.
constexpr s_cop0_count_advance project_cop0_count_advance(
    std::uint32_t count, std::uint32_t compare, std::uint32_t cause, std::uint64_t cycles)
{
    const auto delta = static_cast<std::uint32_t>(compare - count);
    const std::uint64_t distance = delta == 0u ? (std::uint64_t{1} << 32u) : delta;
    const bool hit = cycles >= distance;
    return {static_cast<std::uint32_t>(count + static_cast<std::uint32_t>(cycles)),
        hit ? cause | 0x8000u : cause, hit};
}
}
