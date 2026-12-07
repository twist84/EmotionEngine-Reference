#pragma once

#include <ee_reference/dwarf1.hpp>
#include <ee_reference/elf_json.hpp>

namespace ee_reference::elf
{
inline bool write_dwarf1_json(std::ostream& out,std::span<const s_dwarf1_elf_section> sections)
{
    const auto hex = [&](std::span<const std::uint8_t> bytes)
    {
        out.put('"');
        for (const auto byte : bytes)
        {
            json_detail::byte_hex(out,byte);
        }
        out.put('"');
    };
    out << std::dec << std::noshowpos
        << "{\"kind\":\"elf_dwarf1_observations\",\"interchange_version\":" << interchange_version
        << ",\"profile\":\"explicit_elf32_le_dwarf1\",\"sections\":[";
    bool section_comma=false;
    for (const auto& section : sections)
    {
        if (section_comma) { out << ','; }
        section_comma=true;
        out << "{\"section_index\":" << section.section_index
            << ",\"file_offset\":" << section.file_offset << ",\"records\":[";
        bool record_comma=false;
        for (const auto& record : section.debug.records)
        {
            if (record_comma) { out << ','; }
            record_comma=true;
            using k=e_dwarf1_record_kind;
            const char* kind=record.kind==k::entry?"entry":record.kind==k::padding?"padding":
                record.kind==k::short_record?"short_record":"zero_tail";
            out << "{\"offset\":" << record.offset << ",\"record_kind\":\"" << kind
                << "\",\"length_raw\":";
            if (record.length) { out << *record.length; } else { out << "null"; }
            out << ",\"tag_raw\":";
            if (record.tag) { out << *record.tag; } else { out << "null"; }
            out << ",\"raw_hex\":";
            hex(record.raw);
            out << ",\"attributes\":[";
            bool attribute_comma=false;
            for (const auto& attr : std::span(section.debug.attributes).subspan(
                record.attribute_begin,record.attribute_count))
            {
                if (attribute_comma) { out << ','; }
                attribute_comma=true;
                out << "{\"offset\":" << attr.offset << ",\"identifier\":" << attr.identifier
                    << ",\"form\":" << attr.form() << ",\"value_hex\":";
                hex(attr.raw_value);
                out << ",\"payload_hex\":";
                hex(attr.payload);
                out << ",\"scalar_decimal\":";
                if (attr.scalar) { out << '"' << *attr.scalar << '"'; } else { out << "null"; }
                out << '}';
            }
            out << "]}";
        }
        out << "]}";
    }
    out << "]}\n";
    return static_cast<bool>(out);
}
}
