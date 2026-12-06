#pragma once

#include <ee_reference/device_streams.hpp>
#include <ee_reference/vif_observations.hpp>

#include <vector>

namespace ee_reference::devices
{
enum class e_vif_unit { vif0, vif1 };
using t_vif_vector = std::array<std::uint32_t,4>;

struct s_vif_unpack_state
{
    std::optional<s_vif_cycle> cycle;
    unsigned mode{};
    std::uint32_t mask{};
    t_vif_vector row{}, column{};
    unsigned tops{};
};

constexpr unsigned vif_data_vectors(e_vif_unit unit)
{
    return unit == e_vif_unit::vif0 ? 256u :
        unit == e_vif_unit::vif1 ? 1024u : 0u;
}

enum class e_vif_v3_policy { reject, zero_w };

// The pinned generic runtime's data expansion is one explicit
// candidate. Never silently resolve the V3 fourth-lane discrepancy.
constexpr std::optional<t_vif_vector> expand_vif_vector(unsigned selector,
    std::span<const std::uint8_t> bytes,bool unsigned_value,
    e_vif_v3_policy v3 = e_vif_v3_policy::reject)
{
    const auto* format = find_id(detail::unpack_formats,selector);
    if (!format || !format->defined_in_peer || bytes.size() != format->source_bytes)
    {
        return {};
    }
    t_vif_vector result{};
    if (selector == 15u)
    {
        const auto packed = vif_observation_detail::element(bytes,2u,true);
        for (unsigned lane = 0; lane < 3u; ++lane)
        {
            result[lane] = ((packed >> (lane * 5u)) & 31u) * 8u;
        }
        result[3] = ((packed >> 15u) & 1u) * 128u;
        return result;
    }
    const unsigned count = selector / 4u + 1u;
    const unsigned width = 4u >> (selector % 4u);
    if (count == 3u && v3 != e_vif_v3_policy::zero_w)
    {
        return {};
    }
    for (unsigned lane = 0; lane < count; ++lane)
    {
        result[lane] = vif_observation_detail::element(
            bytes.subspan(lane * width,width),width,unsigned_value);
    }
    if (count <= 2u)
    {
        for (unsigned lane = count; lane < 4u; ++lane)
        {
            result[lane] = result[lane % count];
        }
    }
    return result;
}

struct s_vif_unpack_step
{
    unsigned destination, cycle;
    std::optional<unsigned> source_vector;
};

struct s_vif_unpack_plan
{
    std::vector<s_vif_unpack_step> steps;
    unsigned logical_bytes, padded_bytes;
};

// Raw CL=0 and WL=0 counts are retained as observations by
// vif_payload. This executable candidate refuses them until a
// caller has actual hardware evidence for their contextual behaviour.
inline std::optional<s_vif_unpack_plan> plan_vif_unpack(
    std::uint32_t raw,const s_vif_unpack_state& state,e_vif_unit unit)
{
    const auto code = decode_vif(raw);
    const auto payload = vif_payload(code,state.cycle);
    const unsigned size = vif_data_vectors(unit);
    if (!code.is_unpack() || !payload || size == 0u ||
        state.mode > 3u || !state.cycle || state.cycle->cl == 0u ||
        state.cycle->wl == 0u || state.tops > 1023u ||
        (unit == e_vif_unit::vif0 && (code.immediate & 0x8000u) != 0u))
    {
        return {};
    }
    const unsigned num = code.num == 0u ? 256u : code.num;
    const unsigned cl = state.cycle->cl, wl = state.cycle->wl;
    const auto* format = code.unpack();
    s_vif_unpack_plan plan{{},payload->consumed_vectors * format->source_bytes,
        payload->words * 4u};
    plan.steps.reserve(num);
    unsigned address = code.immediate & (size - 1u);
    if (unit == e_vif_unit::vif1 && (code.immediate & 0x8000u) != 0u)
    {
        address += state.tops;
    }
    unsigned source_index = 0u;
    for (unsigned i = 0u; i < num; ++i)
    {
        const unsigned cycle = i % wl;
        const bool fill = wl > cl && cycle >= cl;
        const auto source = fill ? std::nullopt :
            std::optional<unsigned>{source_index++};
        plan.steps.push_back({address % size,cycle,source});
        ++address;
        if (cl >= wl && cycle + 1u == wl)
        {
            address += cl - wl;
        }
    }
    if (source_index != payload->consumed_vectors)
    {
        return {};
    }
    return plan;
}

// Execute a complete framed payload into the caller's VU data vector
// span. Planning and source validation precede writes. No IRQ, FIFO
// publication, VU interlock or physical fill behaviour is implied.
inline bool execute_vif_unpack(std::uint32_t raw,
    std::span<const std::uint8_t> bytes,s_vif_unpack_state& state,
    e_vif_unit unit,std::span<t_vif_vector> memory,
    e_vif_v3_policy v3 = e_vif_v3_policy::reject)
{
    const auto plan = plan_vif_unpack(raw,state,unit);
    const auto code = decode_vif(raw);
    if (!plan || memory.size() != vif_data_vectors(unit) ||
        bytes.size() != plan->padded_bytes || code.irq ||
        (v3 != e_vif_v3_policy::reject && v3 != e_vif_v3_policy::zero_w))
    {
        return false;
    }
    const unsigned selector = code.command & 15u;
    const auto count = code.unpack()->source_bytes;
    const bool masked = (code.command & 16u) != 0u;
    const bool unsigned_value = (code.immediate & 0x4000u) != 0u;
    std::vector<t_vif_vector> source;
    source.reserve(plan->logical_bytes / count);
    for (unsigned offset = 0u; offset < plan->logical_bytes; offset += count)
    {
        const auto vector = expand_vif_vector(selector,bytes.subspan(offset,count),
            unsigned_value,v3);
        if (!vector)
        {
            return false;
        }
        source.push_back(*vector);
    }
    for (const auto& step : plan->steps)
    {
        const t_vif_vector value = step.source_vector ? source[*step.source_vector] :
            t_vif_vector{};
        for (unsigned lane = 0u; lane < 4u; ++lane)
        {
            const auto result = *observe_vif_lane(lane,step.cycle,state.mask,masked,
                !step.source_vector,state.mode,selector == 15u,value[lane],
                state.row,state.column);
            if (result.destination)
            {
                memory[step.destination][lane] = *result.destination;
            }
            if (result.updated_row)
            {
                state.row[lane] = *result.updated_row;
            }
        }
    }
    return true;
}
}
