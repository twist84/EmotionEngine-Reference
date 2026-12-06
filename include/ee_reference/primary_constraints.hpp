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

// EE-CORE v6.0 p.67: input is the extracted 12-bit MASK, not raw PageMask.
// A zero return means an unspecified ordinary page size, not a zero-byte page.
constexpr std::uint32_t specified_tlb_page_bytes(std::uint32_t mask)
{
    switch (mask)
    {
    case 0x000u: return 0x1000u;
    case 0x003u: return 0x4000u;
    case 0x00fu: return 0x10000u;
    case 0x03fu: return 0x40000u;
    case 0x0ffu: return 0x100000u;
    case 0x3ffu: return 0x400000u;
    case 0xfffu: return 0x1000000u;
    default: return 0;
    }
}

// EE-CORE v6.0 p.65: both G flags are required for ASID bypass.
constexpr bool specified_tlb_global(std::uint32_t entry_lo0, std::uint32_t entry_lo1)
{
    return (entry_lo0 & entry_lo1 & 1u) != 0;
}

constexpr e_spec_constraint specified_tlb_cache_mode(unsigned mode)
{
    // EE-CORE v6.0 pp.65,124: ordinary mapping C field.
    return mode == 2u || mode == 3u || mode == 7u
        ? e_spec_constraint::matches : e_spec_constraint::outside;
}

// EE-CORE v6.0 pp.67,125,140: local configuration only.
// No claim about overlapping TLB entries, permissions or reserved-bit writes.
constexpr e_spec_constraint specified_spram_mapping(std::uint32_t virtual_base,
    std::uint32_t mask, std::uint32_t entry_lo0, std::uint32_t entry_lo1)
{
    if ((entry_lo0 & 0x80000000u) == 0)
    {
        return e_spec_constraint::no_observation;
    }
    return (virtual_base & 0x3fffu) == 0 && mask == 0 &&
        ((entry_lo0 ^ entry_lo1) & 6u) == 0
        ? e_spec_constraint::matches : e_spec_constraint::outside;
}

// EE-VU v6.0 pp.44–46, sections 3.4.1–3.4.4.
// Caller supplies lanes read and still pending from earlier instructions
// for one VF register, not the two halves of the same instruction pair.
constexpr bool specified_vu_micro_vf_read_stall(unsigned reg,
    unsigned pending_lanes, unsigned read_lanes)
{
    return reg > 0 && reg < 32 && (pending_lanes & read_lanes & 15u) != 0;
}

enum class e_spec_vu_write_source { none, lower, upper, cop2_transfer };

// Applies to actual simultaneous writes to the same register, independent
// of overlapping lanes. Caller resolves whether a write really occurs.
constexpr e_spec_vu_write_source specified_vu_write_source(bool lower,
    bool upper, bool cop2_transfer)
{
    return cop2_transfer ? e_spec_vu_write_source::cop2_transfer :
        upper ? e_spec_vu_write_source::upper :
        lower ? e_spec_vu_write_source::lower : e_spec_vu_write_source::none;
}

// T-stage distance to availability in the documented unstalled examples,
// not an instruction scheduler or measured hardware latency.
inline constexpr unsigned specified_vu_fmac_read_spacing = 4;
inline constexpr unsigned specified_vu_div_read_spacing = 7;
}
