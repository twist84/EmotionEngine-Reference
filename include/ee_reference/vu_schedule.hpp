#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <vector>

namespace ee_reference::analysis
{
// A conservative, straight-line scheduling contract. Resource IDs denote
// caller-proven individual components (or indivisible resources). They are
// not decoded register numbers. Implicit effects and aliasing must be supplied.
enum class e_vu_schedule_slot { upper, lower };

struct s_vu_schedule_write
{
    std::uint32_t resource;
    std::uint32_t availability; // cycles from issue, strictly positive
};

struct s_vu_schedule_operation
{
    std::uint32_t row, cycle; // emitted row and actual issue cycle
    e_vu_schedule_slot slot;
    std::uint32_t units; // bit mask of mutually exclusive functional units
    std::uint32_t throughput; // reservation duration, not result latency
    bool fence; // may not share a row or move across another operation
    std::vector<std::uint32_t> reads;
    std::vector<s_vu_schedule_write> writes;
};

enum class e_vu_schedule_error
{
    none, work_limit, invalid_operation, row_cycle_order, slot_collision,
    unit_collision, fence_order, read_before_available, antidependency,
    write_order
};

struct s_vu_schedule_result
{
    e_vu_schedule_error error;
    std::size_t first, second; // source-order indexes
    bool valid() const { return error == e_vu_schedule_error::none; }
};

// This checks a supplied, fully described schedule against source-order
// dependencies; it neither predicts stalls nor certifies architectural legality.
// Reads sample before writes in the same issue pair. No loop or dynamic paths.
inline s_vu_schedule_result check_vu_schedule(
    std::span<const s_vu_schedule_operation> operations,
    std::size_t operation_limit = 256u, std::size_t access_limit = 32u)
{
    using e = e_vu_schedule_error;
    constexpr auto max = std::numeric_limits<std::uint32_t>::max();
    if (operations.size() > operation_limit ||
        operations.size() > 256u || access_limit > 32u)
    {
        return {e::work_limit,0u,0u};
    }
    for (std::size_t i = 0u; i < operations.size(); ++i)
    {
        const auto& op = operations[i];
        if (op.reads.size() > access_limit || op.writes.size() > access_limit)
        {
            return {e::work_limit,i,i};
        }
        if ((op.slot != e_vu_schedule_slot::upper && op.slot != e_vu_schedule_slot::lower) ||
            op.throughput == 0u || op.throughput > max - op.cycle)
        {
            return {e::invalid_operation,i,i};
        }
        for (std::size_t a = 0u; a < op.writes.size(); ++a)
        {
            const auto& w = op.writes[a];
            if (w.availability == 0u || w.availability > max - op.cycle)
            {
                return {e::invalid_operation,i,i};
            }
            for (std::size_t b = 0u; b < a; ++b)
            {
                if (op.writes[b].resource == w.resource)
                {
                    return {e::invalid_operation,i,i};
                }
            }
        }
    }
    for (std::size_t i = 0u; i < operations.size(); ++i)
    {
        const auto& a = operations[i];
        for (std::size_t j = i + 1u; j < operations.size(); ++j)
        {
            const auto& b = operations[j];
            if ((a.row < b.row) != (a.cycle < b.cycle) ||
                (a.row == b.row) != (a.cycle == b.cycle) ||
                (a.row < b.row && b.row - a.row > b.cycle - a.cycle) ||
                (b.row < a.row && a.row - b.row > a.cycle - b.cycle))
            {
                return {e::row_cycle_order,i,j};
            }
            if (a.row == b.row && a.slot == b.slot)
            {
                return {e::slot_collision,i,j};
            }
            if ((a.fence || b.fence) && a.cycle >= b.cycle)
            {
                return {e::fence_order,i,j};
            }
            if ((a.units & b.units) != 0u)
            {
                const auto& earlier = a.cycle <= b.cycle ? a : b;
                const auto& later = a.cycle <= b.cycle ? b : a;
                if (later.cycle - earlier.cycle < earlier.throughput)
                {
                    return {e::unit_collision,i,j};
                }
            }
            for (const auto& w : b.writes)
            {
                for (const auto resource : a.reads)
                {
                    if (resource == w.resource && a.cycle > b.cycle)
                    {
                        return {e::antidependency,i,j};
                    }
                }
                for (const auto& previous : a.writes)
                {
                    if (previous.resource == w.resource &&
                        (a.cycle >= b.cycle ||
                         a.cycle + previous.availability >= b.cycle + w.availability))
                    {
                        return {e::write_order,i,j};
                    }
                }
            }
        }
        for (const auto resource : a.reads)
        {
            // Only the most recent source-order producer is the RAW edge.
            bool found = false;
            for (std::size_t j = i; j > 0u && !found; --j)
            {
                const auto& producer = operations[j - 1u];
                for (const auto& w : producer.writes)
                {
                    if (w.resource == resource)
                    {
                        found = true;
                        if (a.cycle < producer.cycle + w.availability)
                        {
                            return {e::read_before_available,j - 1u,i};
                        }
                        break;
                    }
                }
            }
        }
    }
    return {e::none,operations.size(),operations.size()};
}
}
