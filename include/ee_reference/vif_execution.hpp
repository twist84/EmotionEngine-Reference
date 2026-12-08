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

// Bounded packet context, not MMIO register storage or a FIFO.
struct s_vif_packet_state
{
    s_vif_unpack_state unpack;
    unsigned base{}, offset{}, top{}, itop{}, itops{}, mark{};
    bool dbf{}, mark_pending{};
};

using t_vif_micro_pair = std::array<std::uint32_t,2>;

constexpr unsigned vif_micro_pairs(e_vif_unit unit)
{
    return unit == e_vif_unit::vif0 ? 512u :
        unit == e_vif_unit::vif1 ? 2048u : 0u;
}

enum class e_vif_packet_error
{
    framing, invalid_context, unsupported_command, external_boundary,
    irq_requires_context, invalid_unpack
};

struct s_vif_packet_retirement
{
    std::size_t next_offset;
    unsigned uploaded_pairs;
};

// Acknowledgment is explicitly caller supplied: this does not launch
// VU code, prove execution completion or deliver interrupts.
constexpr bool acknowledge_vif1_start(s_vif_packet_state& state)
{
    if (state.base > 1023u || state.offset > 1023u ||
        state.unpack.tops > 1023u || state.itops > 1023u)
    {
        return false;
    }
    state.top = state.unpack.tops;
    state.itop = state.itops;
    state.dbf = !state.dbf;
    state.unpack.tops = (state.base + (state.dbf ? state.offset : 0u)) & 1023u;
    return true;
}

// Retire a single complete local command. Every external operation
// stops at its original offset: launch, flush, IRQ and PATH requests
// require separately established acceptance and scheduling context.
inline std::expected<s_vif_packet_retirement,e_vif_packet_error> retire_vif_packet(
    std::span<const std::uint8_t> bytes,std::size_t offset,s_vif_packet_state& state,
    e_vif_unit unit,std::span<t_vif_vector> data,std::span<t_vif_micro_pair> micro,
    e_vif_v3_policy v3 = e_vif_v3_policy::reject)
{
    const auto size = vif_data_vectors(unit);
    const auto micro_size = vif_micro_pairs(unit);
    if (size == 0u || data.size() != size || micro.size() != micro_size ||
        state.unpack.mode > 3u || state.unpack.tops >= size ||
        state.base > 1023u || state.offset > 1023u ||
        state.top >= size || state.itop >= size || state.itops >= size ||
        state.mark > 65535u ||
        (state.unpack.cycle && (state.unpack.cycle->cl > 255u ||
            state.unpack.cycle->wl > 255u)))
    {
        return std::unexpected(e_vif_packet_error::invalid_context);
    }
    const auto entry = read_vif_entry(bytes,offset,state.unpack.cycle);
    if (!entry)
    {
        return std::unexpected(e_vif_packet_error::framing);
    }
    const auto& code = entry->code;
    if (code.irq)
    {
        return std::unexpected(e_vif_packet_error::irq_requires_context);
    }
    const auto payload = bytes.subspan(offset + 4u,entry->next_offset - offset - 4u);
    s_vif_packet_retirement result{entry->next_offset,0u};
    if (code.is_unpack())
    {
        if (!execute_vif_unpack(code.raw,payload,state.unpack,unit,data,v3))
        {
            return std::unexpected(e_vif_packet_error::invalid_unpack);
        }
        return result;
    }
    switch (code.command)
    {
    case 0x00u: break;
    case 0x01u: state.unpack.cycle = entry->next_cycle; break;
    case 0x02u:
        if (unit != e_vif_unit::vif1)
        {
            return std::unexpected(e_vif_packet_error::unsupported_command);
        }
        state.offset = code.immediate & 1023u;
        state.dbf = false;
        state.unpack.tops = state.base;
        break;
    case 0x03u:
        if (unit != e_vif_unit::vif1)
        {
            return std::unexpected(e_vif_packet_error::unsupported_command);
        }
        state.base = code.immediate & 1023u;
        break;
    case 0x04u: state.itops = code.immediate & (size - 1u); break;
    case 0x05u: state.unpack.mode = code.immediate & 3u; break;
    case 0x07u:
        state.mark = code.immediate;
        state.mark_pending = true;
        break;
    case 0x20u: state.unpack.mask = detail::stream_u32(payload,0u); break;
    case 0x30u:
    case 0x31u:
        {
            // Read the complete caller-owned payload before publishing any lane.
            t_vif_vector staged{};
            for (unsigned lane = 0; lane < 4u; ++lane)
            {
                staged[lane] = detail::stream_u32(payload,lane * 4u);
            }
            auto& values = code.command == 0x30u ? state.unpack.row : state.unpack.column;
            values = staged;
        }
        break;
    case 0x4au:
        {
            const unsigned count = code.num == 0u ? 256u : code.num;
            // Snapshot the complete payload before writing caller-owned micro memory.
            // The input byte span may overlap that destination.
            std::array<t_vif_micro_pair,256> staged{};
            for (unsigned i = 0u; i < count; ++i)
            {
                staged[i] = {detail::stream_u32(payload,i * 8u),
                    detail::stream_u32(payload,i * 8u + 4u)};
            }
            for (unsigned i = 0u; i < count; ++i)
            {
                const unsigned address = (code.immediate + i) % micro_size;
                micro[address] = staged[i];
            }
            result.uploaded_pairs = count;
        }
        break;
    case 0x06u:
    case 0x11u:
    case 0x13u:
    case 0x15u:
    case 0x50u:
    case 0x51u:
        if (unit != e_vif_unit::vif1)
        {
            return std::unexpected(e_vif_packet_error::unsupported_command);
        }
        return std::unexpected(e_vif_packet_error::external_boundary);
    case 0x10u:
    case 0x14u:
    case 0x17u:
        return std::unexpected(e_vif_packet_error::external_boundary);
    default:
        return std::unexpected(e_vif_packet_error::unsupported_command);
    }
    return result;
}
}
