#pragma once

#include <ee_reference/dwarf1.hpp>

namespace ee_reference::elf
{
enum class e_dwarf1_target { entry, padding, short_record, zero_tail, interior, outside };
enum class e_dwarf1_range { missing, duplicate, reversed, empty, ordered };

struct s_dwarf1_reference
{
    std::size_t source_offset, attribute_offset;
    std::uint16_t identifier;
    std::uint32_t target;
    e_dwarf1_target target_kind;
    bool forward;
    bool compilation_unit_end_candidate;
};

struct s_dwarf1_metadata
{
    std::size_t offset;
    std::uint16_t tag;
    std::vector<std::span<const std::uint8_t>> names, producers;
    std::vector<std::uint32_t> low_pc, high_pc;
    e_dwarf1_range range;
};

struct s_dwarf1_associations
{
    std::vector<s_dwarf1_reference> references;
    std::vector<s_dwarf1_metadata> metadata;
};

// Accepts a section returned by read_dwarf1, whose records are ordered
// and whose attribute index intervals have been validated. No traversal
// of references, no relocation and no executable ownership inferred.
inline s_dwarf1_associations observe_dwarf1_associations(const s_dwarf1_section& debug)
{
    s_dwarf1_associations result;
    const auto size = debug.records.empty() ? 0u :
        debug.records.back().offset + debug.records.back().raw.size();
    for (const auto& record : debug.records)
    {
        if (record.kind != e_dwarf1_record_kind::entry || !record.tag)
        {
            continue;
        }
        const auto tag = *record.tag;
        const bool metadata = tag == 0x11u || tag == 0x03u || tag == 0x06u ||
            tag == 0x14u || tag == 0x1du;
        s_dwarf1_metadata entry{record.offset,tag,{},{},{},{},e_dwarf1_range::missing};
        for (const auto& attr : std::span(debug.attributes).subspan(
            record.attribute_begin,record.attribute_count))
        {
            if (attr.form() == 2u && attr.scalar)
            {
                const auto target = static_cast<std::uint32_t>(*attr.scalar);
                const auto iter = std::lower_bound(debug.records.begin(),debug.records.end(),target,
                    [](const s_dwarf1_record& item,std::uint32_t offset)
                    {
                        return item.offset < offset;
                    });
                auto kind = target >= size ? e_dwarf1_target::outside : e_dwarf1_target::interior;
                if (iter != debug.records.end() && iter->offset == target)
                {
                    switch (iter->kind)
                    {
                    case e_dwarf1_record_kind::entry: kind=e_dwarf1_target::entry; break;
                    case e_dwarf1_record_kind::padding: kind=e_dwarf1_target::padding; break;
                    case e_dwarf1_record_kind::short_record: kind=e_dwarf1_target::short_record; break;
                    case e_dwarf1_record_kind::zero_tail: kind=e_dwarf1_target::zero_tail; break;
                    }
                }
                result.references.push_back({record.offset,attr.offset,attr.identifier,target,kind,
                    target>record.offset,tag==0x11u && attr.identifier==0x12u && target>=size});
            }
            if (metadata)
            {
                if (attr.identifier==0x38u)
                {
                    entry.names.push_back(attr.payload);
                }
                else if (attr.identifier==0x258u)
                {
                    entry.producers.push_back(attr.payload);
                }
                else if (attr.identifier==0x111u && attr.scalar)
                {
                    entry.low_pc.push_back(static_cast<std::uint32_t>(*attr.scalar));
                }
                else if (attr.identifier==0x121u && attr.scalar)
                {
                    entry.high_pc.push_back(static_cast<std::uint32_t>(*attr.scalar));
                }
            }
        }
        if (metadata)
        {
            if (entry.low_pc.size()>1u || entry.high_pc.size()>1u)
            {
                entry.range=e_dwarf1_range::duplicate;
            }
            else if (entry.low_pc.size()==1u && entry.high_pc.size()==1u)
            {
                const auto low=entry.low_pc.front(), high=entry.high_pc.front();
                entry.range=low>high?e_dwarf1_range::reversed:
                    low==high?e_dwarf1_range::empty:e_dwarf1_range::ordered;
            }
            result.metadata.push_back(std::move(entry));
        }
    }
    return result;
}
}
