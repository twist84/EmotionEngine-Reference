#pragma once

#include <ee_reference/symbol_ranges.hpp>
#include <ee_reference/elf_json.hpp>

namespace ee_reference::analysis
{
inline bool write_symbol_ranges_json(std::ostream& out,const s_symbol_ranges& result)
{
    out << std::dec << std::noshowpos << "{\"kind\":\"symbol_function_ranges\",\"interchange_version\":"
        << interchange_version << ",\"coordinate_space\":\""
        << (result.section_relative ? "section_relative_bytes" : "linked_virtual_bytes")
        << "\",\"symbols_examined\":" << result.symbols_examined << ",\"records\":[";
    const auto optional_number = [&](const auto& value)
    {
        if (value)
        {
            out << *value;
        }
        else
        {
            out << "null";
        }
    };
    for (std::size_t i = 0u; i < result.records.size(); ++i)
    {
        const auto& r = result.records[i];
        if (i != 0u)
        {
            out << ',';
        }
        out << "{\"table\":" << r.table << ",\"index\":" << r.index << ",\"name_hex\":";
        elf::json_detail::name_hex(out,r.name);
        out << ",\"value\":" << r.value << ",\"size\":" << r.size
            << ",\"section\":" << r.section << ",\"info\":" << unsigned(r.info)
            << ",\"other\":" << unsigned(r.other) << ",\"status\":\""
            << symbol_range_status_name(r.status) << "\",\"section_offset\":";
        optional_number(r.section_offset);
        out << ",\"file_offset\":";
        optional_number(r.file_offset);
        out << ",\"program\":";
        optional_number(r.program);
        out << '}';
    }
    out << "],\"relations\":[";
    for (std::size_t i = 0u; i < result.relations.size(); ++i)
    {
        const auto& r = result.relations[i];
        if (i != 0u)
        {
            out << ',';
        }
        out << "{\"first\":" << r.first << ",\"second\":" << r.second
            << ",\"kind\":\"" << symbol_range_relation_name(r.kind) << "\"}";
    }
    out << "]}\n";
    return static_cast<bool>(out);
}
}
