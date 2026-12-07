#pragma once

#include <ee_reference/interval_coverage.hpp>
#include <ee_reference/symbol_ranges.hpp>

namespace ee_reference::analysis
{
struct s_symbol_coverage
{
    // Map each coverage interval index to the original symbol record index.
    // The caller retains all other records, including entry-only and unknown.
    std::vector<std::size_t> range_records;
    s_interval_coverage coverage;
};

// Section-relative coordinates are deliberately isolated by section even
// for linked files, preserving section provenance and avoiding cross-section
// ownership inference. No guessed extent for zero-sized symbols.
inline std::expected<s_symbol_coverage,e_interval_coverage_error> observe_symbol_coverage(
    const s_symbol_ranges& ranges, s_interval_coverage_limits limits = {})
{
    using e = e_interval_coverage_error;
    s_symbol_coverage result;
    std::vector<s_coverage_interval> intervals;
    if (ranges.records.size() > limits.intervals)
    {
        return std::unexpected(e::work_limit);
    }
    for (std::size_t i = 0u; i < ranges.records.size(); ++i)
    {
        const auto& record = ranges.records[i];
        if (record.status != e_symbol_range_status::declared_range)
        {
            continue;
        }
        if (!record.section_offset || record.section == 0u || record.section >= 0xff00u ||
            record.size == 0u)
        {
            return std::unexpected(e::invalid_interval);
        }
        const std::uint64_t begin = *record.section_offset;
        intervals.push_back({record.section,begin,begin + record.size});
        result.range_records.push_back(i);
    }
    auto coverage = observe_interval_coverage(intervals,limits);
    if (!coverage)
    {
        return std::unexpected(coverage.error());
    }
    result.coverage = std::move(*coverage);
    return result;
}
}
