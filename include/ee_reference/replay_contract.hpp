#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <utility>

namespace ee_reference::analysis
{
// Space IDs refer to caller-normalized byte identities, not virtual addresses
// or an inferred EE memory map. Aliases must already be resolved.
struct s_replay_range
{
    std::uint32_t space;
    std::uint64_t address;
    std::span<const std::uint8_t> bytes;
};

struct s_replay_call
{
    std::uint32_t kind;
    std::uint64_t target;
    std::optional<std::span<const std::uint8_t>> arguments, result;
    bool effects_complete;
};

enum class e_replay_event_kind { read, write, external_call };

struct s_replay_event
{
    e_replay_event_kind kind;
    s_replay_range memory;
    s_replay_call call;
};

struct s_replay_capture
{
    bool entry_complete, exit_complete, trace_complete;
    std::span<const s_replay_range> initial;
    std::span<const s_replay_call> expected_calls;
    std::span<const s_replay_event> events;
};

enum class e_replay_contract_status
{
    consistent, incomplete_capture, work_limit, invalid_range, conflicting_initial,
    invalid_event, unknown_read, read_mismatch, unknown_call, call_mismatch,
    extra_call, missing_call
};

struct s_replay_contract_result
{
    e_replay_contract_status status;
    std::size_t index, byte_offset;
    bool consistent() const { return status == e_replay_contract_status::consistent; }
};

// Validate only supplied trace consistency, never infer coverage of actual
// execution. Complete context/effects/trace assertions come from the caller.
// External effects must be represented in the ordered memory event stream.
// Empty *known* call arguments/results are valid (e.g. void); null is unknown.
inline s_replay_contract_result audit_replay_contract(const s_replay_capture& capture)
{
    using e = e_replay_contract_status;
    constexpr std::size_t max_records=65536u, max_bytes=1048576u, max_known=65536u;
    if (!capture.entry_complete || !capture.exit_complete || !capture.trace_complete)
    {
        return {e::incomplete_capture,0u,0u};
    }
    if (capture.initial.size()>max_records ||
        capture.expected_calls.size()>max_records-capture.initial.size() ||
        capture.events.size()>max_records-capture.initial.size()-capture.expected_calls.size())
    {
        return {e::work_limit,0u,0u};
    }
    std::size_t remaining=max_bytes;
    const auto charge=[&](std::size_t n)
    {
        if (n>remaining)
        {
            return false;
        }
        remaining-=n;
        return true;
    };
    const auto valid_range=[](const s_replay_range& range)
    {
        return !range.bytes.empty() &&
            range.bytes.size()-1u <= UINT64_MAX-range.address;
    };
    const auto known_call=[](const s_replay_call& call)
    {
        return call.arguments.has_value() && call.result.has_value() && call.effects_complete;
    };
    const auto charge_call=[&](const s_replay_call& call)
    {
        return charge(call.arguments->size()) && charge(call.result->size());
    };
    std::map<std::pair<std::uint32_t,std::uint64_t>,std::uint8_t> memory;
    for (std::size_t i=0u;i<capture.initial.size();++i)
    {
        const auto& range=capture.initial[i];
        if (!valid_range(range))
        {
            return {e::invalid_range,i,0u};
        }
        if (!charge(range.bytes.size()))
        {
            return {e::work_limit,i,0u};
        }
        for (std::size_t j=0u;j<range.bytes.size();++j)
        {
            const auto [it,inserted]=memory.emplace(
                std::pair{range.space,range.address+j},range.bytes[j]);
            if (!inserted && it->second!=range.bytes[j])
            {
                return {e::conflicting_initial,i,j};
            }
            if (memory.size()>max_known)
            {
                return {e::work_limit,i,j};
            }
        }
    }
    for (std::size_t i=0u;i<capture.expected_calls.size();++i)
    {
        const auto& call=capture.expected_calls[i];
        if (!known_call(call))
        {
            return {e::unknown_call,i,0u};
        }
        if (!charge_call(call))
        {
            return {e::work_limit,i,0u};
        }
    }
    std::size_t next_call=0u;
    for (std::size_t i=0u;i<capture.events.size();++i)
    {
        const auto& event=capture.events[i];
        if (event.kind==e_replay_event_kind::external_call)
        {
            if (next_call>=capture.expected_calls.size())
            {
                return {e::extra_call,i,0u};
            }
            const auto& expected=capture.expected_calls[next_call++];
            if (!known_call(event.call))
            {
                return {e::unknown_call,i,0u};
            }
            if (!charge_call(event.call))
            {
                return {e::work_limit,i,0u};
            }
            if (expected.kind!=event.call.kind || expected.target!=event.call.target ||
                !std::ranges::equal(*expected.arguments,*event.call.arguments) ||
                !std::ranges::equal(*expected.result,*event.call.result))
            {
                return {e::call_mismatch,i,0u};
            }
            continue;
        }
        if (event.kind!=e_replay_event_kind::read && event.kind!=e_replay_event_kind::write)
        {
            return {e::invalid_event,i,0u};
        }
        const auto& range=event.memory;
        if (!valid_range(range))
        {
            return {e::invalid_range,i,0u};
        }
        if (!charge(range.bytes.size()))
        {
            return {e::work_limit,i,0u};
        }
        for (std::size_t j=0u;j<range.bytes.size();++j)
        {
            const auto key=std::pair{range.space,range.address+j};
            if (event.kind==e_replay_event_kind::write)
            {
                memory[key]=range.bytes[j];
                if (memory.size()>max_known)
                {
                    return {e::work_limit,i,j};
                }
            }
            else
            {
                const auto it=memory.find(key);
                if (it==memory.end())
                {
                    return {e::unknown_read,i,j};
                }
                if (it->second!=range.bytes[j])
                {
                    return {e::read_mismatch,i,j};
                }
            }
        }
    }
    if (next_call!=capture.expected_calls.size())
    {
        return {e::missing_call,next_call,0u};
    }
    return {e::consistent,capture.events.size(),0u};
}
}
