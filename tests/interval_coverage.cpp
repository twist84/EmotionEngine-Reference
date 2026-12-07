#include <ee_reference/interval_coverage.hpp>
#include <ee_reference/symbol_coverage.hpp>

#include <array>
#include <limits>

namespace a = ee_reference::analysis;
using e = a::e_interval_coverage_error;

int main()
{
    // Unsorted nested, duplicate, touching and disjoint candidates.
    constexpr std::array<a::s_coverage_interval,7> input{{
        {1u,0x1040u,0x1050u},{1u,0x1000u,0x1100u},
        {1u,0x1020u,0x1030u},{1u,0x1020u,0x1030u},
        {1u,0x1100u,0x1110u},{1u,0x1200u,0x1210u},
        {2u,0x1020u,0x1030u}}};
    const auto report = a::observe_interval_coverage(input);
    if (!report || report->spaces.size() != 2u || report->segments.size() != 9u)
    {
        return 1;
    }
    const auto& first = report->spaces[0];
    if (first.space != 1u || first.begin != 0x1000u || first.end != 0x1210u ||
        first.covered_bytes != 0x120u || first.overlap_bytes != 0x20u ||
        first.gap_bytes != 0xf0u || first.components != 2u ||
        report->spaces[1].covered_bytes != 0x10u || report->spaces[1].components != 1u)
    {
        return 2;
    }
    const auto& segments = report->segments;
    if (segments[1].members != std::vector<std::size_t>{1u,2u,3u} ||
        segments[3].members != std::vector<std::size_t>{0u,1u} ||
        segments[5].members != std::vector<std::size_t>{4u} ||
        segments[6].begin != 0x1110u || segments[6].end != 0x1200u ||
        !segments[6].members.empty() ||
        segments[8].members != std::vector<std::size_t>{6u})
    {
        return 3;
    }
    const auto empty = a::observe_interval_coverage({});
    if (!empty || !empty->segments.empty() || !empty->spaces.empty())
    {
        return 4;
    }
    for (const auto invalid : {a::s_coverage_interval{0u,3u,3u},
        a::s_coverage_interval{0u,4u,3u},a::s_coverage_interval{0u,0u,0x100000001ULL}})
    {
        const auto bad = a::observe_interval_coverage(std::span(&invalid,1u));
        if (bad || bad.error() != e::invalid_interval)
        {
            return 5;
        }
    }
    constexpr std::array<a::s_coverage_interval,2> boundary{{
        {0u,0u,0x100000000ULL},{std::numeric_limits<std::uint64_t>::max(),
            0xffffffffULL,0x100000000ULL}}};
    const auto edge = a::observe_interval_coverage(boundary);
    if (!edge || edge->spaces[0].covered_bytes != 0x100000000ULL ||
        edge->spaces[1].covered_bytes != 1u)
    {
        return 6;
    }
    for (const auto limits : {a::s_interval_coverage_limits{6u,9u,12u},
        a::s_interval_coverage_limits{7u,8u,12u},a::s_interval_coverage_limits{7u,9u,10u}})
    {
        const auto bad = a::observe_interval_coverage(input,limits);
        if (bad || bad.error() != e::work_limit)
        {
            return 7;
        }
    }
    // All exact budget boundaries must succeed: 7 intervals, 9 spans, 11 memberships.
    if (!a::observe_interval_coverage(input,{7u,9u,11u}))
    {
        return 8;
    }
    using s = a::e_symbol_range_status;
    a::s_symbol_ranges symbols{true,4u,{
        {2u,1u,"unknown",0u,0u,1u,2u,0u,s::entry_only,0u,0u,{}},
        {2u,2u,"first",0u,16u,1u,2u,0u,s::declared_range,0u,0u,{}},
        {2u,3u,"bad",0u,16u,1u,2u,0u,s::mapping_conflict,{},{},{}},
        {2u,4u,"alias",0u,16u,1u,2u,0u,s::declared_range,0u,0u,{}}},{}};
    const auto projected = a::observe_symbol_coverage(symbols);
    if (!projected || projected->range_records != std::vector<std::size_t>{1u,3u} ||
        projected->coverage.spaces.size() != 1u ||
        projected->coverage.spaces[0].overlap_bytes != 16u ||
        projected->coverage.segments[0].members != std::vector<std::size_t>{0u,1u})
    {
        return 9;
    }
    symbols.records[1].section_offset.reset();
    const auto bad = a::observe_symbol_coverage(symbols);
    if (bad || bad.error() != e::invalid_interval)
    {
        return 10;
    }
    return 0;
}
