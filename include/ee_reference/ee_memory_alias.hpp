#pragma once

#include <ee_reference/primary_constraints.hpp>

#include <array>

namespace ee_reference::analysis
{
struct s_ee_alias_context
{
    std::uint32_t status;
    unsigned k0;
    std::uint8_t asid;
    std::span<const s_spec_tlb_entry> entries;
    bool complete_tlb;
    std::uint32_t ram_bytes; // caller-confirmed ordinary RAM extent at physical zero
};

struct s_ee_alias_access
{
    std::optional<std::uint32_t> address;
    unsigned bytes;
    bool write;
};

enum class e_ee_alias_storage { ram, scratchpad };
struct s_ee_alias_byte
{
    std::optional<s_spec_translation> translation;
    std::optional<e_ee_alias_storage> storage;
    std::optional<std::uint32_t> offset;
};

enum class e_ee_alias_kind
{
    invalid, unresolved, disjoint, read_only_overlap,
    read_after_write, write_after_read, write_after_write
};

struct s_ee_alias_observation
{
    e_ee_alias_kind kind;
    std::array<s_ee_alias_byte,16> earlier, later;
    // Bit i identifies a byte in that operand which aliases any byte
    // of the other operand. Absent masks are not evidence of disjointness.
    std::optional<std::uint16_t> earlier_mask, later_mask;
};

// Storage coordinate comparison in one supplied translation snapshot.
// No alignment, instruction legality, cache coherence, permissions beyond
// the underlying translation query, MMIO side effects or runtime ordering
// verdict. Do not use as a memory-access fusion or motion proof.
inline s_ee_alias_observation observe_ee_memory_alias(const s_ee_alias_context& context,
    s_ee_alias_access earlier,s_ee_alias_access later)
{
    using k=e_ee_alias_kind;
    using s=e_ee_alias_storage;
    s_ee_alias_observation result{k::invalid,{},{},{},{}};
    const auto valid=[](s_ee_alias_access access)
    {
        return access.bytes>0u && access.bytes<=16u &&
            (!access.address || std::uint64_t{*access.address}+access.bytes<=0x100000000ULL);
    };
    if (!valid(earlier) || !valid(later) || context.entries.size()>48u ||
        context.ram_bytes>0x02000000u)
    {
        return result;
    }
    result.kind=k::unresolved;
    const auto project=[&](s_ee_alias_access access,auto& output)
    {
        if (!access.address)
        {
            return false;
        }
        bool complete=true;
        for (unsigned i=0u;i<access.bytes;++i)
        {
            auto& byte=output[i];
            const auto address=*access.address+i;
            const auto segment=specified_ee_segment(context.status,address);
            if (segment.kind==e_spec_segment::mapped && !context.complete_tlb)
            {
                complete=false;
                continue;
            }
            byte.translation=specified_ee_translate(context.status,context.k0,
                context.entries,address,context.asid,access.write);
            const auto& t=*byte.translation;
            if (t.kind==e_spec_translation::main_memory && t.physical &&
                *t.physical<context.ram_bytes)
            {
                byte.storage=s::ram;
                byte.offset=*t.physical;
            }
            else if (t.kind==e_spec_translation::scratchpad && t.scratch_offset &&
                *t.scratch_offset<16384u)
            {
                byte.storage=s::scratchpad;
                byte.offset=*t.scratch_offset;
            }
            else
            {
                complete=false;
            }
        }
        return complete;
    };
    const bool earlier_complete=project(earlier,result.earlier);
    const bool later_complete=project(later,result.later);
    if (!earlier_complete || !later_complete)
    {
        return result;
    }
    std::uint16_t earlier_mask=0u,later_mask=0u;
    for (unsigned i=0u;i<earlier.bytes;++i)
    {
        for (unsigned j=0u;j<later.bytes;++j)
        {
            const auto& a=result.earlier[i];
            const auto& b=result.later[j];
            if (a.storage==b.storage && a.offset==b.offset)
            {
                earlier_mask|=static_cast<std::uint16_t>(1u<<i);
                later_mask|=static_cast<std::uint16_t>(1u<<j);
            }
        }
    }
    result.earlier_mask=earlier_mask;
    result.later_mask=later_mask;
    result.kind=earlier_mask==0u?k::disjoint:
        earlier.write?(later.write?k::write_after_write:k::read_after_write):
        (later.write?k::write_after_read:k::read_only_overlap);
    return result;
}
}
