#pragma once

#include <ee_reference/reference.hpp>

namespace ee_reference
{
// Specified operand subset, not a complete legality classifier.
enum class e_spec_constraint { no_observation, matches, outside };

constexpr e_spec_constraint specified_fcr_index(bool write, unsigned index)
{
    // EE-ISA v6.0, pp.353–354.
    return index == 31u || (!write && index == 0u)
        ? e_spec_constraint::matches : e_spec_constraint::outside;
}

constexpr e_spec_constraint specified_wired_value(std::uint32_t value)
{
    // EE-CORE v6.0, p.68; outside is not a predicted exception.
    return value <= 47u ? e_spec_constraint::matches : e_spec_constraint::outside;
}

constexpr e_spec_constraint specified_vu_unit(const s_instruction& instruction, e_vu_unit unit)
{
    if (instruction.domain != e_domain::vu_lower)
    {
        return e_spec_constraint::no_observation;
    }
    // EE-VU v6.0 pp.20, 181, 194, 196–198.
    const auto name = instruction.name;
    if (name == "xitop")
    {
        return e_spec_constraint::matches;
    }
    if (name == "mfp" || name == "waitp" || name == "xgkick" || name == "xtop" ||
        name == "esadd" || name == "ersadd" || name == "eleng" || name == "erleng" ||
        name == "eatanxy" || name == "eatanxz" || name == "esum" || name == "ercpr" ||
        name == "esqrt" || name == "ersqrt" || name == "esin" || name == "eatan" || name == "eexp")
    {
        return unit == e_vu_unit::vu1 ? e_spec_constraint::matches : e_spec_constraint::outside;
    }
    return e_spec_constraint::no_observation;
}

constexpr std::uint32_t specified_xitop(e_vu_unit unit, std::uint32_t itop)
{
    // EE-VU v6.0 p.197.
    return itop & (unit == e_vu_unit::vu0 ? 0xffu : 0x3ffu);
}

constexpr e_spec_constraint specified_vu_e_delay(const s_instruction& instruction, bool e_delay)
{
    // EE-VU v6.0 pp.196–198.
    if (instruction.domain == e_domain::vu_lower &&
        (instruction.name == "xgkick" || instruction.name == "xitop" || instruction.name == "xtop"))
    {
        return e_delay ? e_spec_constraint::outside : e_spec_constraint::matches;
    }
    return e_spec_constraint::no_observation;
}
}
