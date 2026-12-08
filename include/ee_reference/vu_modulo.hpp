#pragma once

#include <ee_reference/vu_schedule.hpp>

#include <array>
#include <optional>

namespace ee_reference::analysis
{
struct s_vu_modulo_operation
{
    std::uint32_t offset;
    e_vu_schedule_slot slot;
    std::uint32_t units, duration;
};

struct s_vu_modulo_edge
{
    std::size_t producer, consumer;
    std::uint32_t distance, delay;
};

enum class e_vu_modulo_error
{
    none, work_limit, invalid_period, invalid_operation, invalid_edge,
    self_overlap, slot_collision, unit_collision, dependence
};

struct s_vu_modulo_result
{
    e_vu_modulo_error error;
    std::size_t first, second;
    bool valid() const { return error == e_vu_modulo_error::none; }
};

// Caller supplies ALL relevant dependencies and exclusive resources.
// This verifies an infinite periodic kernel; no inferred renaming, aliasing,
// control flow, trip count or architectural timing.
inline s_vu_modulo_result check_vu_modulo_schedule(
    std::uint32_t period,std::span<const s_vu_modulo_operation> ops,
    std::span<const s_vu_modulo_edge> edges)
{
    using e = e_vu_modulo_error;
    if (period == 0u)
    {
        return {e::invalid_period,0u,0u};
    }
    if (period > 4096u || ops.size() > 256u || edges.size() > 4096u)
    {
        return {e::work_limit,0u,0u};
    }
    // Fold each resource reservation separately. Slot occupancy is one cycle.
    constexpr std::size_t resources = 34u;
    const auto empty = ops.size();
    std::vector<std::array<std::size_t,resources>> table(period);
    for (auto& row : table)
    {
        row.fill(empty);
    }
    for (std::size_t i = 0u; i < ops.size(); ++i)
    {
        const auto& op = ops[i];
        if ((op.slot != e_vu_schedule_slot::upper && op.slot != e_vu_schedule_slot::lower) ||
            op.duration == 0u)
        {
            return {e::invalid_operation,i,i};
        }
        if (op.units != 0u && op.duration > period)
        {
            return {e::self_overlap,i,i};
        }
        const auto phase = op.offset % period;
        const auto slot = op.slot == e_vu_schedule_slot::upper ? 32u : 33u;
        auto& owner = table[phase][slot];
        if (owner != empty)
        {
            return {e::slot_collision,owner,i};
        }
        owner = i;
        for (unsigned bit = 0u; bit < 32u; ++bit)
        {
            if ((op.units & (std::uint32_t{1} << bit)) == 0u)
            {
                continue;
            }
            for (std::uint32_t delta = 0u; delta < op.duration; ++delta)
            {
                auto& unit_owner = table[(phase + delta) % period][bit];
                if (unit_owner != empty)
                {
                    return {e::unit_collision,unit_owner,i};
                }
                unit_owner = i;
            }
        }
    }
    for (const auto& edge : edges)
    {
        if (edge.producer >= ops.size() || edge.consumer >= ops.size())
        {
            return {e::invalid_edge,edge.producer,edge.consumer};
        }
        // Maximum product of two uint32 values fits uint64; period is bounded
        // well below that maximum, so adding the offset is also safe.
        const auto available = std::uint64_t{ops[edge.producer].offset} + edge.delay;
        const auto use = std::uint64_t{ops[edge.consumer].offset} +
            std::uint64_t{edge.distance} * period;
        if (use < available)
        {
            return {e::dependence,edge.producer,edge.consumer};
        }
    }
    return {e::none,empty,empty};
}

struct s_vu_modulo_window
{
    std::uint64_t first,last;
};

// Zero trips emit no issue for this operation. This is a coordinate
// projection only; it does not verify a finite schedule or loop guards.
constexpr std::optional<s_vu_modulo_window> vu_modulo_issue_window(
    std::uint32_t period,std::uint32_t offset,std::uint32_t trips)
{
    if (period == 0u || trips == 0u)
    {
        return {};
    }
    return s_vu_modulo_window{offset,std::uint64_t{offset} +
        std::uint64_t{trips - 1u} * period};
}
}
