#pragma once

#include <ee_reference/dwarf1_associations.hpp>
#include <ee_reference/elf_json.hpp>

namespace ee_reference::elf
{
inline bool write_dwarf1_associations_json(std::ostream& out,
    std::span<const s_dwarf1_elf_section> sections)
{
    const auto hex_list = [&](const auto& values)
    {
        out << '[';
        bool comma=false;
        for (const auto value : values)
        {
            if (comma) { out << ','; }
            comma=true;
            out.put('"');
            for (auto byte : value) { json_detail::byte_hex(out,byte); }
            out.put('"');
        }
        out << ']';
    };
    const auto numbers = [&](const auto& values)
    {
        out << '[';
        bool comma=false;
        for (const auto value : values)
        {
            if (comma) { out << ','; }
            comma=true;
            out << value;
        }
        out << ']';
    };
    out << std::dec << std::noshowpos
        << "{\"kind\":\"elf_dwarf1_associations\",\"interchange_version\":" << interchange_version
        << ",\"sections\":[";
    bool section_comma=false;
    for (const auto& section : sections)
    {
        if (section_comma) { out << ','; }
        section_comma=true;
        const auto observations=observe_dwarf1_associations(section.debug);
        out << "{\"section_index\":" << section.section_index << ",\"file_offset\":"
            << section.file_offset << ",\"references\":[";
        bool comma=false;
        for (const auto& ref : observations.references)
        {
            if (comma) { out << ','; }
            comma=true;
            using k=e_dwarf1_target;
            const char* kind=ref.target_kind==k::entry?"entry":ref.target_kind==k::padding?"padding":
                ref.target_kind==k::short_record?"short_record":ref.target_kind==k::zero_tail?"zero_tail":
                ref.target_kind==k::interior?"interior":"outside";
            out << "{\"source_offset\":" << ref.source_offset << ",\"attribute_offset\":"
                << ref.attribute_offset << ",\"identifier\":" << ref.identifier << ",\"target_raw\":"
                << ref.target << ",\"target_kind\":\"" << kind << "\",\"forward\":"
                << (ref.forward?"true":"false") << ",\"compilation_unit_end_candidate\":"
                << (ref.compilation_unit_end_candidate?"true":"false") << '}';
        }
        out << "],\"metadata\":[";
        comma=false;
        for (const auto& item : observations.metadata)
        {
            if (comma) { out << ','; }
            comma=true;
            using k=e_dwarf1_range;
            const char* range=item.range==k::missing?"missing":item.range==k::duplicate?"duplicate":
                item.range==k::reversed?"reversed":item.range==k::empty?"empty":"ordered";
            out << "{\"offset\":" << item.offset << ",\"tag_raw\":" << item.tag << ",\"names_hex\":";
            hex_list(item.names);
            out << ",\"producers_hex\":";
            hex_list(item.producers);
            out << ",\"low_pc_raw\":";
            numbers(item.low_pc);
            out << ",\"high_pc_raw\":";
            numbers(item.high_pc);
            out << ",\"range_status\":\"" << range << "\"}";
        }
        out << "]}";
    }
    out << "]}\n";
    return static_cast<bool>(out);
}
}
