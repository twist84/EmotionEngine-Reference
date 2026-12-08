#pragma once

#include <ee_reference/vu_modulo.hpp>

#include <algorithm>

namespace ee_reference::analysis
{
struct s_vu_finite_event
{
    std::size_t operation;
    std::uint32_t iteration;
    std::uint64_t cycle;
};

struct s_vu_finite_edge
{
    s_vu_modulo_edge dependency;
    // Availability of all pre-iteration-zero values for this edge.
    std::optional<std::uint64_t> live_in_ready;
};

enum class e_vu_finite_error
{
    none, work_limit, invalid_period, invalid_operation, invalid_edge,
    invalid_event, duplicate_event, missing_event, wrong_cycle,
    slot_collision, unit_collision, missing_live_in, dependence
};

struct s_vu_finite_result
{
    e_vu_finite_error error;
    std::size_t index;
    std::uint32_t iteration;
    bool valid() const { return error == e_vu_finite_error::none; }
};

// A finite unfolding, not a proof of an arbitrary transformed loop.
// Coordinates are relative to the first logical iteration. Resource and
// dependency descriptions must already include all relevant effects.
inline s_vu_finite_result check_vu_finite_loop(
    std::uint32_t period,std::uint32_t trips,
    std::span<const s_vu_modulo_operation> ops,
    std::span<const s_vu_finite_edge> edges,
    std::span<const s_vu_finite_event> events)
{
    using e = e_vu_finite_error;
    if (period == 0u)
    {
        return {e::invalid_period,0u,0u};
    }
    if (period > 4096u || ops.size() > 256u || edges.size() > 4096u ||
        events.size() > 65536u || trips > 65536u ||
        std::uint64_t{trips} * ops.size() > 65536u ||
        std::uint64_t{trips} * edges.size() > 16000000u)
    {
        return {e::work_limit,0u,0u};
    }
    for (std::size_t i = 0u; i < ops.size(); ++i)
    {
        const auto& op = ops[i];
        if ((op.slot != e_vu_schedule_slot::upper && op.slot != e_vu_schedule_slot::lower) ||
            op.duration == 0u)
        {
            return {e::invalid_operation,i,0u};
        }
    }
    for (std::size_t i = 0u; i < edges.size(); ++i)
    {
        const auto& edge = edges[i].dependency;
        if (edge.producer >= ops.size() || edge.consumer >= ops.size())
        {
            return {e::invalid_edge,i,0u};
        }
    }
    std::vector<bool> seen(ops.size()*trips,false);
    for (std::size_t i = 0u; i < events.size(); ++i)
    {
        const auto& event = events[i];
        if (event.operation >= ops.size() || event.iteration >= trips)
        {
            return {e::invalid_event,i,event.iteration};
        }
        const auto key = std::size_t{event.iteration} * ops.size() + event.operation;
        if (seen[key])
        {
            return {e::duplicate_event,i,event.iteration};
        }
        seen[key] = true;
        const auto expected = std::uint64_t{event.iteration} * period + ops[event.operation].offset;
        if (event.cycle != expected)
        {
            return {e::wrong_cycle,i,event.iteration};
        }
    }
    for (std::size_t i = 0u; i < seen.size(); ++i)
    {
        if (!seen[i])
        {
            return {e::missing_event,i%ops.size(),static_cast<std::uint32_t>(i/ops.size())};
        }
    }
    std::vector<std::size_t> order(events.size());
    for (std::size_t i = 0u; i < order.size(); ++i)
    {
        order[i] = i;
    }
    std::sort(order.begin(),order.end(),[&](std::size_t a,std::size_t b)
    {
        if (events[a].cycle != events[b].cycle)
        {
            return events[a].cycle < events[b].cycle;
        }
        return a < b;
    });
    std::array<std::uint64_t,34> ready{};
    for (const auto index : order)
    {
        const auto& event = events[index];
        const auto& op = ops[event.operation];
        const auto slot = op.slot == e_vu_schedule_slot::upper ? 32u : 33u;
        if (ready[slot] > event.cycle)
        {
            return {e::slot_collision,index,event.iteration};
        }
        ready[slot] = event.cycle + 1u;
        for (unsigned bit = 0u; bit < 32u; ++bit)
        {
            if ((op.units & (std::uint32_t{1} << bit)) == 0u)
            {
                continue;
            }
            if (ready[bit] > event.cycle)
            {
                return {e::unit_collision,index,event.iteration};
            }
            // Coordinates are bounded above by uint32 offset + period*trips.
            ready[bit] = event.cycle + op.duration;
        }
    }
    for (std::size_t i = 0u; i < edges.size(); ++i)
    {
        const auto& entry = edges[i];
        const auto& edge = entry.dependency;
        for (std::uint32_t iteration = 0u; iteration < trips; ++iteration)
        {
            const auto use = std::uint64_t{iteration} * period + ops[edge.consumer].offset;
            if (iteration < edge.distance)
            {
                if (!entry.live_in_ready)
                {
                    return {e::missing_live_in,i,iteration};
                }
                if (use < *entry.live_in_ready)
                {
                    return {e::dependence,i,iteration};
                }
            }
            else
            {
                const auto available = std::uint64_t{iteration-edge.distance} * period +
                    ops[edge.producer].offset + edge.delay;
                if (use < available)
                {
                    return {e::dependence,i,iteration};
                }
            }
        }
    }
    return {e::none,0u,0u};
}
}
