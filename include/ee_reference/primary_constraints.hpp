#pragma once

#include <ee_reference/reference.hpp>

namespace ee_reference
{
// Specified operand subset, not a complete legality classifier.
enum class e_spec_constraint { no_observation, matches, outside };

struct s_spec_encoding
{
    e_domain domain;
    std::string_view name;
    std::uint32_t mask, value;
    unsigned printed_page;
};

// Selected independently checked complete fixed-field patterns.
// R5900 rows: EE-ISA. VU rows: EE-VU. All version 6.0.
// This does not establish exception behavior for unmatched fields.
inline constexpr s_spec_encoding specified_encodings[] =
{
    {e_domain::r5900, "div", 0xfc00ffffu, 0x0000001au, 51},
    {e_domain::r5900, "divu", 0xfc00ffffu, 0x0000001bu, 53},
    {e_domain::r5900, "lui", 0xffe00000u, 0x3c000000u, 78},
    {e_domain::r5900, "phmsbh", 0xfc0007ffu, 0x70000549u, 211},
    {e_domain::r5900, "bc0tl", 0xffff0000u, 0x41030000u, 293},
    {e_domain::r5900, "tlbr", 0xffffffffu, 0x42000001u, 338},
    {e_domain::r5900, "abs_s", 0xffff003fu, 0x46000005u, 342},
    {e_domain::r5900, "cfc1", 0xffe007ffu, 0x44400000u, 353},
    {e_domain::r5900, "ctc1", 0xffe007ffu, 0x44c00000u, 354},
    {e_domain::r5900, "sqrt_s", 0xffe0f83fu, 0x46000004u, 376},
    {e_domain::vu_lower, "iaddi", 0xffe0003fu, 0x80000032u, 159},
    {e_domain::cop2_macro, "viaddi", 0xffe0003fu, 0x4a000032u, 258},
};

constexpr e_spec_constraint specified_encoding_fields(const s_instruction& instruction,
    std::uint32_t word)
{
    for (const auto& row : specified_encodings)
    {
        if (instruction.domain == row.domain && instruction.name == row.name)
        {
            return (word & row.mask) == row.value
                ? e_spec_constraint::matches : e_spec_constraint::outside;
        }
    }
    return e_spec_constraint::no_observation;
}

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
