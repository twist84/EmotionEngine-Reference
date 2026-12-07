#pragma once

#include <ee_reference/primary_constraints.hpp>

namespace ee_reference
{
// Raw COP0 register representation, unlike s_spec_tlb_entry::mask.
struct s_spec_tlb_registers
{
    std::uint32_t page_mask, entry_hi, entry_lo0, entry_lo1;
};

// EE-ISA v6.0 pp.338–340, EE-CORE pp.65,67,124: field projection
// for an ordinary entry only. Not a committed TLB write or timing model.
// Reject reserved register bits, cache values and unsupported masks.
constexpr std::optional<s_spec_tlb_entry> specified_tlb_write_fields(s_spec_tlb_registers regs)
{
    const auto mask = regs.page_mask >> 13u;
    if ((regs.page_mask & ~0x01ffe000u) != 0u || specified_tlb_page_bytes(mask) == 0u ||
        (regs.entry_hi & 0x1f00u) != 0u || ((regs.entry_lo0 | regs.entry_lo1) & 0xfc000000u) != 0u ||
        specified_tlb_cache_mode((regs.entry_lo0 >> 3u) & 7u) != e_spec_constraint::matches ||
        specified_tlb_cache_mode((regs.entry_lo1 >> 3u) & 7u) != e_spec_constraint::matches)
    {
        return {};
    }
    const auto global = regs.entry_lo0 & regs.entry_lo1 & 1u;
    return s_spec_tlb_entry{regs.entry_hi & ~regs.page_mask,
        (regs.entry_lo0 & ~1u) | global, (regs.entry_lo1 & ~1u) | global, mask};
}

// Canonical ordinary TLBR register image from an entry represented in
// register fields (G duplicated on read). No scratchpad readback: its
// PageMask is undefined. Preserve PFN bits even if ignored by translation.
constexpr std::optional<s_spec_tlb_registers> specified_tlb_read_fields(const s_spec_tlb_entry& entry)
{
    if (specified_tlb_page_bytes(entry.mask) == 0u)
    {
        return {};
    }
    const auto raw_mask = entry.mask << 13u;
    const auto projected = specified_tlb_write_fields({raw_mask, entry.entry_hi, entry.entry_lo0, entry.entry_lo1});
    if (!projected)
    {
        return {};
    }
    return s_spec_tlb_registers{raw_mask, projected->entry_hi, projected->entry_lo0, projected->entry_lo1};
}

enum class e_spec_tlb_probe { hit, miss, multiple, unspecified };

struct s_spec_tlb_probe
{
    e_spec_tlb_probe kind;
    std::uint32_t index_value;
    std::uint32_t index_known_mask;
};

// EE-ISA p.337 and EE-CORE p.63. Require the complete ordered ordinary
// 48-slot snapshot; a smaller list cannot establish an architectural miss.
// V/D/PFN/cache are not match predicates. Scratchpad probe matching is
// deliberately outside scope. Unknown Index bits are zero in index_value,
// not known-zero bits. No COP0 usability, placement or timing inference.
constexpr s_spec_tlb_probe specified_tlb_probe(std::span<const s_spec_tlb_entry> entries,
    std::uint32_t entry_hi)
{
    using e = e_spec_tlb_probe;
    if (entries.size() != 48u || (entry_hi & 0x1f00u) != 0u)
    {
        return {e::unspecified, 0, 0};
    }
    std::optional<std::uint32_t> selected;
    bool multiple = false;
    for (std::size_t i = 0; i < entries.size(); ++i)
    {
        const auto& entry = entries[i];
        const auto page = specified_tlb_page_bytes(entry.mask);
        if (page == 0u || ((entry.entry_lo0 | entry.entry_lo1) & 0xfc000000u) != 0u ||
            (entry.entry_hi & 0x1f00u) != 0u)
        {
            return {e::unspecified, 0, 0};
        }
        const auto pair_mask = ~(page * 2u - 1u);
        if ((entry.entry_hi & pair_mask) == (entry_hi & pair_mask) &&
            (specified_tlb_global(entry.entry_lo0, entry.entry_lo1) ||
                (entry.entry_hi & 255u) == (entry_hi & 255u)))
        {
            multiple = multiple || selected.has_value();
            selected = static_cast<std::uint32_t>(i);
        }
    }
    if (multiple)
    {
        return {e::multiple, 0, 0};
    }
    if (selected)
    {
        return {e::hit, *selected, 0xffffffffu};
    }
    return {e::miss, 0x80000000u, 0xffffffc0u};
}

// Adjacent dynamically executed instruction and placement supplied by caller.
enum class e_spec_tlb_successor { unknown, sync_p, eret, memory_access, other };
enum class e_spec_tlb_placement { unknown, unmapped, global_mapped, non_global_mapped };

struct s_spec_tlb_sequence
{
    e_spec_constraint successor, placement;
};

// EE-ISA v6.0 pp.337–340. These are separate scoped constraints, not
// proof of correct execution. A non-barrier immediate successor of a
// write does not establish whether a later required barrier is reached.
constexpr s_spec_tlb_sequence specified_tlb_sequence(std::uint32_t word,
    e_spec_tlb_successor successor, e_spec_tlb_placement placement)
{
    using c = e_spec_constraint;
    using s = e_spec_tlb_successor;
    using p = e_spec_tlb_placement;
    s_spec_tlb_sequence result{c::no_observation, c::no_observation};
    if (word == 0x42000008u) // TLBP
    {
        if (successor == s::memory_access)
        {
            result.successor = c::outside;
        }
        else if (successor == s::sync_p || successor == s::eret || successor == s::other)
        {
            result.successor = c::matches;
        }
    }
    else if (word == 0x42000001u || word == 0x42000002u || word == 0x42000006u)
    {
        if (successor == s::sync_p || successor == s::eret)
        {
            result.successor = c::matches;
        }
        else if (word == 0x42000001u && (successor == s::memory_access || successor == s::other))
        {
            result.successor = c::outside;
        }
        if (placement == p::unmapped || placement == p::global_mapped)
        {
            result.placement = c::matches;
        }
        else if (placement == p::non_global_mapped)
        {
            result.placement = c::outside;
        }
    }
    return result;
}
}
