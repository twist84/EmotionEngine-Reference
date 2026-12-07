#pragma once

#include <ee_reference/symbol_coverage.hpp>
#include <ee_reference/symbol_ranges_json.hpp>

namespace ee_reference::analysis
{
// Embed the existing symbol inventory unchanged, including every excluded
// observation. Segment members index range_records, not the symbol table.
inline bool write_symbol_coverage_json(std::ostream& out,const s_symbol_ranges& ranges,
    const s_symbol_coverage& result)
{
    out << std::dec << std::noshowpos << "{\"kind\":\"symbol_interval_coverage\",\"interchange_version\":"
        << interchange_version << ",\"coordinate_space\":\"section_relative_bytes\","
        << "\"symbol_inventory\":";
    if (!write_symbol_ranges_json(out,ranges))
    {
        return false;
    }
    out << ",\"range_records\":[";
    for (std::size_t i = 0u; i < result.range_records.size(); ++i)
    {
        if (i != 0u)
        {
            out << ',';
        }
        out << result.range_records[i];
    }
    out << "],\"spaces\":[";
    for (std::size_t i = 0u; i < result.coverage.spaces.size(); ++i)
    {
        const auto& s = result.coverage.spaces[i];
        if (i != 0u)
        {
            out << ',';
        }
        out << "{\"section\":" << s.space << ",\"begin\":" << s.begin << ",\"end\":" << s.end
            << ",\"covered_bytes\":" << s.covered_bytes << ",\"overlap_bytes\":" << s.overlap_bytes
            << ",\"gap_bytes\":" << s.gap_bytes << ",\"components\":" << s.components << '}';
    }
    out << "],\"segments\":[";
    for (std::size_t i = 0u; i < result.coverage.segments.size(); ++i)
    {
        const auto& s = result.coverage.segments[i];
        if (i != 0u)
        {
            out << ',';
        }
        out << "{\"section\":" << s.space << ",\"begin\":" << s.begin << ",\"end\":" << s.end
            << ",\"members\":[";
        for (std::size_t j = 0u; j < s.members.size(); ++j)
        {
            if (j != 0u)
            {
                out << ',';
            }
            out << s.members[j];
        }
        out << "]}";
    }
    out << "]}\n";
    return static_cast<bool>(out);
}
}
