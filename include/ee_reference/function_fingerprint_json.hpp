#pragma once

#include <ee_reference/function_fingerprint.hpp>
#include <ee_reference/elf_json.hpp>

#include <iomanip>

namespace ee_reference::analysis
{
inline bool write_function_fingerprint_json(std::ostream& out,const s_function_fingerprint& result)
{
    out << std::dec << std::noshowpos << std::nouppercase << std::noshowbase
        << "{\"kind\":\"function_range_fingerprint\",\"interchange_version\":"
        << interchange_version << ",\"coordinate_space\":\"section_relative_bytes\""
        << ",\"section_index\":" << result.section << ",\"offset\":" << result.offset
        << ",\"size\":" << result.size << ",\"hash_algorithm\":\"fnv1a64_le32_v1\""
        << ",\"raw_hash\":\"" << std::hex << std::setw(16) << std::setfill('0') << result.raw_hash
        << "\",\"shape_hash\":\"" << std::setw(16) << result.shape_hash
        << "\""<< std::dec << std::setfill(' ') << ",\"words\":[";
    for (std::size_t i = 0u; i < result.words.size(); ++i)
    {
        const auto& w = result.words[i];
        if (i != 0u)
        {
            out << ',';
        }
        out << "{\"range_offset\":" << i * 4u << ",\"raw\":" << w.raw
            << ",\"normalized\":" << w.normalized << ",\"mask\":" << w.mask
            << ",\"relocation\":";
        if (!w.relocation)
        {
            out << "null";
        }
        else
        {
            const auto& r = *w.relocation;
            out << "{\"section_index\":" << r.section << ",\"index\":" << r.index
                << ",\"symbol_table\":" << r.symbol_table << ",\"offset\":" << r.record.offset
                << ",\"info\":" << r.record.info << ",\"type\":" << unsigned(r.record.type)
                << ",\"symbol_index\":" << r.record.symbol_field << ",\"explicit_addend\":";
            if (r.record.explicit_addend)
            {
                out << *r.record.explicit_addend;
            }
            else
            {
                out << "null";
            }
            out << ",\"symbol_name_hex\":";
            elf::json_detail::name_hex(out,r.symbol_name);
            out << ",\"symbol_value\":" << r.symbol_value << ",\"symbol_section\":" << r.symbol_section
                << ",\"symbol_info\":" << unsigned(r.symbol_info)
                << ",\"symbol_other\":" << unsigned(r.symbol_other) << '}';
        }
        out << '}';
    }
    out << "]}\n";
    return static_cast<bool>(out);
}
}
