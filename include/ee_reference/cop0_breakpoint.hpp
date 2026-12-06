#pragma once

#include <cstdint>
#include <optional>

namespace ee_reference
{
struct s_cop0_breakpoints
{
    std::uint32_t bpc{}, iab{}, iabm{}, dab{}, dabm{}, dvb{}, dvbm{};
};

enum class e_cop0_breakpoint_access { instruction, read, write };
enum class e_cop0_breakpoint_status { no_match, matched, need_value, invalid_context };
enum class e_cop0_bed_policy { unresolved, prose_disable, diagram_enable };

struct s_cop0_breakpoint_result
{
    e_cop0_breakpoint_status status;
    std::uint32_t bpc;
    bool trigger;
    std::optional<bool> debug_exception;
};

// EE-CORE v6.0 pp.169–173. Match on the caller-observed virtual
// address and (when required) already normalized comparison value.
// BED polarity is disputed within the manual. Do not choose a
// physical exception result by default.
constexpr s_cop0_breakpoint_result observe_cop0_breakpoint(
    const s_cop0_breakpoints& state, std::uint32_t status,
    e_cop0_breakpoint_access access, std::uint32_t address,
    std::optional<std::uint32_t> value = {},
    e_cop0_bed_policy policy = e_cop0_bed_policy::unresolved)
{
    using result = e_cop0_breakpoint_status;
    const bool instruction = access == e_cop0_breakpoint_access::instruction;
    const bool store = access == e_cop0_breakpoint_access::write;
    if ((!instruction && !store && access != e_cop0_breakpoint_access::read) ||
        (instruction && (address & 3u) != 0u) ||
        (policy != e_cop0_bed_policy::unresolved && policy != e_cop0_bed_policy::prose_disable &&
            policy != e_cop0_bed_policy::diagram_enable))
    {
        return {result::invalid_context, state.bpc, false, {}};
    }
    if ((status & 4u) != 0u)
    {
        return {result::no_match, state.bpc, false, false};
    }
    unsigned mode = 0u;
    if ((status & 2u) != 0u)
    {
        mode = 0u; // level 1 handler, separate from ordinary kernel
    }
    else
    {
        const unsigned ksu = (status >> 3u) & 3u;
        if (ksu == 3u)
        {
            return {result::invalid_context, state.bpc, false, {}};
        }
        mode = ksu + 1u;
    }
    const unsigned mode_bit = (instruction ? 23u : 18u) + mode;
    const unsigned enable_bit = instruction ? 31u : store ? 29u : 30u;
    const auto target = instruction ? state.iab & ~3u : state.dab;
    const auto mask = instruction ? state.iabm & ~3u : state.dabm;
    if ((state.bpc & (1u << mode_bit)) == 0u ||
        (state.bpc & (1u << enable_bit)) == 0u ||
        ((address ^ target) & mask) != 0u)
    {
        return {result::no_match, state.bpc, false, false};
    }
    if (!instruction && (state.bpc & 0x10000000u) != 0u)
    {
        if (!value)
        {
            return {result::need_value, state.bpc, false, {}};
        }
        if (((*value ^ state.dvb) & state.dvbm) != 0u)
        {
            return {result::no_match, state.bpc, false, false};
        }
    }
    const bool bed = (state.bpc & 0x8000u) != 0u;
    std::optional<bool> exception;
    if (policy != e_cop0_bed_policy::unresolved)
    {
        exception = policy == e_cop0_bed_policy::prose_disable ? !bed : bed;
    }
    return {result::matched, state.bpc | (instruction ? 1u : store ? 4u : 2u),
        (state.bpc & (instruction ? 0x20000u : 0x10000u)) != 0u, exception};
}

// BPC's diagram names only these fields. Report reserved bits rather
// than assuming how an unsupported write to them is stored.
inline constexpr std::uint32_t cop0_bpc_field_mask = 0xf7bf8007u;

constexpr std::optional<std::uint32_t> specified_breakpoint_write(unsigned selector,
    std::uint32_t value)
{
    switch (selector)
    {
    case 0u:
        if ((value & ~cop0_bpc_field_mask) != 0u)
        {
            return {};
        }
        return value;
    case 2u:
    case 3u:
        return value & ~3u;
    case 4u:
    case 5u:
    case 6u:
    case 7u:
        return value;
    default:
        return {};
    }
}
}
