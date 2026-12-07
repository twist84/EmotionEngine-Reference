#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <set>
#include <span>
#include <tuple>
#include <vector>

namespace ee_reference::analysis
{
struct s_coverage_interval
{
    std::uint64_t space; // caller-provided coordinate/instance identity
    std::uint64_t begin, end; // half-open byte interval in a 32-bit address space
};

struct s_coverage_segment
{
    std::uint64_t space, begin, end;
    std::vector<std::size_t> members; // input indices, not inferred owners
};

struct s_coverage_space
{
    std::uint64_t space, begin, end; // envelope of supplied intervals
    std::uint64_t covered_bytes, overlap_bytes, gap_bytes;
    std::size_t components; // connected union; touching ranges are connected
};

struct s_interval_coverage
{
    std::vector<s_coverage_space> spaces;
    std::vector<s_coverage_segment> segments; // includes internal gaps
};

struct s_interval_coverage_limits
{
    std::size_t intervals = 65536u, segments = 131072u, memberships = 1000000u;
};

enum class e_interval_coverage_error { invalid_interval, work_limit };

// Partition at every distinct endpoint, preserving all candidate identities.
// Empty intervals are not extents; use separate entry-only observations.
// A gap is merely absence of supplied extents, not proof of unused memory.
// Different spaces never combine. Exhaustion returns no partial report.
inline std::expected<s_interval_coverage,e_interval_coverage_error> observe_interval_coverage(
    std::span<const s_coverage_interval> intervals, s_interval_coverage_limits limits = {})
{
    using e = e_interval_coverage_error;
    if (intervals.size() > limits.intervals)
    {
        return std::unexpected(e::work_limit);
    }
    struct s_event
    {
        std::uint64_t space, position;
        std::size_t member;
        bool begin;
    };
    std::vector<s_event> events;
    for (std::size_t i = 0u; i < intervals.size(); ++i)
    {
        const auto& v = intervals[i];
        if (v.begin >= v.end || v.end > 0x100000000ULL)
        {
            return std::unexpected(e::invalid_interval);
        }
        events.push_back({v.space,v.begin,i,true});
        events.push_back({v.space,v.end,i,false});
    }
    std::sort(events.begin(),events.end(),[](const s_event& a,const s_event& b)
    {
        return std::tuple{a.space,a.position,a.begin,a.member} <
            std::tuple{b.space,b.position,b.begin,b.member};
    });
    s_interval_coverage result;
    std::size_t cursor = 0u;
    while (cursor < events.size())
    {
        const auto space = events[cursor].space;
        auto previous = events[cursor].position;
        s_coverage_space summary{space,previous,previous,0u,0u,0u,0u};
        std::set<std::size_t> active;
        bool prior_covered = false;
        while (cursor < events.size() && events[cursor].space == space)
        {
            const auto position = events[cursor].position;
            if (position != previous)
            {
                if (result.segments.size() >= limits.segments || active.size() > limits.memberships)
                {
                    return std::unexpected(e::work_limit);
                }
                limits.memberships -= active.size();
                const auto length = position - previous;
                if (active.empty())
                {
                    summary.gap_bytes += length;
                }
                else
                {
                    summary.covered_bytes += length;
                    if (active.size() > 1u)
                    {
                        summary.overlap_bytes += length;
                    }
                    if (!prior_covered)
                    {
                        ++summary.components;
                    }
                }
                prior_covered = !active.empty();
                result.segments.push_back({space,previous,position,
                    std::vector<std::size_t>(active.begin(),active.end())});
            }
            // Consume the entire coincident endpoint before observing the
            // next span. No zero-width gap or overlap at touching endpoints.
            for (; cursor < events.size() && events[cursor].space == space &&
                events[cursor].position == position; ++cursor)
            {
                const auto& event = events[cursor];
                if (event.begin)
                {
                    active.insert(event.member);
                }
                else
                {
                    active.erase(event.member);
                }
            }
            previous = position;
        }
        summary.end = previous;
        result.spaces.push_back(summary);
    }
    return result;
}
}
