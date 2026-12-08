#include <ee_reference/replay_contract.hpp>

#include <array>
#include <limits>
#include <vector>

namespace a=ee_reference::analysis;
using k=a::e_replay_event_kind;
using e=a::e_replay_contract_status;

int main()
{
    const std::array<std::uint8_t,3> entry{1,2,3},after{1,9,3};
    const std::array<std::uint8_t,1> change{9},argument{7},result{8};
    const std::array initial{a::s_replay_range{1,0x1000,entry}};
    const std::array calls{a::s_replay_call{2,0x2000,std::span(argument),std::span(result),true}};
    const std::array events{
        a::s_replay_event{k::read,initial[0],{}},
        a::s_replay_event{k::external_call,{},calls[0]},
        a::s_replay_event{k::write,{1,0x1001,change},{}},
        a::s_replay_event{k::read,{1,0x1000,after},{}}
    };
    a::s_replay_capture capture{true,true,true,initial,calls,events};
    if (!a::audit_replay_contract(capture).consistent())
    {
        return 1;
    }
    capture.trace_complete=false;
    if (a::audit_replay_contract(capture).status!=e::incomplete_capture)
    {
        return 2;
    }
    capture.trace_complete=true;
    auto altered=events;
    capture.events=altered;
    altered[3].memory.space=2;
    if (a::audit_replay_contract(capture).status!=e::unknown_read)
    {
        return 3;
    }
    altered=events;altered[3].memory.bytes=entry;
    const auto mismatch=a::audit_replay_contract(capture);
    if (mismatch.status!=e::read_mismatch || mismatch.index!=3u || mismatch.byte_offset!=1u)
    {
        return 4;
    }
    altered=events;altered[1].call.result.reset();
    if (a::audit_replay_contract(capture).status!=e::unknown_call)
    {
        return 5;
    }
    altered=events;altered[1].call.effects_complete=false;
    if (a::audit_replay_contract(capture).status!=e::unknown_call)
    {
        return 6;
    }
    altered=events;altered[1].call.target++;
    if (a::audit_replay_contract(capture).status!=e::call_mismatch)
    {
        return 7;
    }
    altered=events;capture.expected_calls={};
    if (a::audit_replay_contract(capture).status!=e::extra_call)
    {
        return 8;
    }
    capture.expected_calls=calls;capture.events=std::span(events).first(1u);
    if (a::audit_replay_contract(capture).status!=e::missing_call)
    {
        return 9;
    }
    const std::array conflict{initial[0],a::s_replay_range{1,0x1001,change}};
    capture.initial=conflict;
    if (a::audit_replay_contract(capture).status!=e::conflicting_initial)
    {
        return 10;
    }
    const std::array overflow{a::s_replay_range{1,std::numeric_limits<std::uint64_t>::max(),entry}};
    capture.initial=overflow;
    if (a::audit_replay_contract(capture).status!=e::invalid_range)
    {
        return 11;
    }
    const std::vector<std::uint8_t> bytes(65537u);
    const std::array large{a::s_replay_range{1,0,bytes}};
    capture.initial=large;
    if (a::audit_replay_contract(capture).status!=e::work_limit)
    {
        return 12;
    }
    // A known empty external argument/result is not a missing capture.
    const std::array empty_calls{a::s_replay_call{0,1,
        std::span<const std::uint8_t>{},std::span<const std::uint8_t>{},true}};
    const std::array empty_events{a::s_replay_event{k::external_call,{},empty_calls[0]}};
    capture={true,true,true,{},empty_calls,empty_events};
    if (!a::audit_replay_contract(capture).consistent())
    {
        return 13;
    }
    return 0;
}
