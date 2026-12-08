#include <ee_reference/execution_residency.hpp>

#include <array>

namespace a = ee_reference::analysis;
namespace elf = ee_reference::elf;
using k = a::e_residency_event;
using s = a::e_residency_status;
using e = a::e_residency_error;
using f = a::e_feedback_status;
using t_bytes = std::array<std::uint8_t,256>;

void put(t_bytes& b,std::size_t p,std::uint32_t v,unsigned width=4u)
{
    for (unsigned i=0u;i<width;++i)
    {
        b[p+i]=static_cast<std::uint8_t>(v>>(8u*i));
    }
}

t_bytes fixture(std::uint32_t tail)
{
    t_bytes b{};
    b[0]=0x7fu;b[1]='E';b[2]='L';b[3]='F';b[4]=1;b[5]=1;b[6]=1;
    put(b,16,2,2);put(b,18,8,2);put(b,20,1);
    put(b,24,0x1000);put(b,28,52);
    put(b,40,52,2);put(b,42,32,2);put(b,44,1,2);
    put(b,52,1);put(b,56,128);put(b,60,0x1000);
    put(b,68,16);put(b,72,32);put(b,76,5);put(b,80,4);
    put(b,128,0x24020001u);put(b,132,0x03e00008u);
    put(b,136,tail);
    return b;
}

int main()
{
    const auto first=fixture(0u),second=fixture(0x24420001u);
    const auto one=elf::c_file::open(first),two=elf::c_file::open(second);
    if (!one || !two)
    {
        return 1;
    }
    const std::array bindings{
        a::s_residency_binding{{1u,3u,&*one},0x1000u,32u},
        a::s_residency_binding{{1u,4u,&*two},0x1000u,32u},
        a::s_residency_binding{{2u,1u,&*two},0x1008u,8u},
        a::s_residency_binding{{3u,1u,&*two},0x1020u,16u}};
    const auto before=a::s_residency_window{0x1004u,0x1000u,
        std::span(first).subspan(128u,16u)};
    const auto after=a::s_residency_window{0x1004u,0x1000u,
        std::span(second).subspan(128u,16u)};
    const auto load=[](std::uint64_t key,std::uint64_t gen)
    {
        return a::s_residency_event{k::load,key,gen,{}};
    };
    const auto unload=[](std::uint64_t key,std::uint64_t gen)
    {
        return a::s_residency_event{k::unload,key,gen,{}};
    };
    const auto capture=[](std::uint64_t key,std::uint64_t gen,a::s_residency_window window)
    {
        return a::s_residency_event{k::capture,key,gen,window};
    };
    const std::array events{
        capture(1u,3u,before),load(1u,3u),capture(1u,3u,before),
        load(3u,1u),capture(1u,3u,before),load(2u,1u),
        capture(1u,3u,before),unload(2u,1u),capture(1u,3u,before),
        unload(1u,3u),capture(1u,3u,before),load(1u,4u),
        capture(1u,3u,before),capture(1u,4u,before),capture(1u,4u,after),
        capture(99u,1u,after),
        capture(1u,4u,{0x1020u,0x1020u,std::span(second).subspan(128u,4u)}),
        capture(1u,4u,{0x1010u,0x1010u,std::span(second).subspan(144u,4u)}),
        capture(1u,4u,{0x1001u,0x1000u,after.code})};
    const auto result=a::observe_execution_residency(bindings,events,true);
    constexpr std::array statuses{s::inactive,s::feedback_checked,s::feedback_checked,
        s::overlapping_ranges,s::feedback_checked,s::inactive,s::stale_generation,
        s::feedback_checked,s::feedback_checked,s::missing_identity,s::outside_range,
        s::feedback_checked,s::invalid_window};
    constexpr std::array<std::size_t,13> indices{0,2,4,6,8,10,12,13,14,15,16,17,18};
    if (!result || result->size()!=statuses.size())
    {
        return 2;
    }
    for (std::size_t i=0u;i<statuses.size();++i)
    {
        const auto& observation=(*result)[i];
        if (observation.event_index!=indices[i] || observation.status!=statuses[i] ||
            observation.feedback.has_value()!=(statuses[i]==s::feedback_checked))
        {
            return 3;
        }
        if (observation.feedback)
        {
            const auto expected=i==7u?f::byte_mismatch:i==11u?f::mapping_failed:f::matched_window;
            if (observation.feedback->status!=expected ||
                (expected==f::matched_window && observation.feedback->file_offset!=132u))
            {
                return 4;
            }
        }
    }
    const std::array implicit_replace{load(1u,3u),load(1u,4u)};
    const std::array stale_unload{load(1u,4u),unload(1u,3u)};
    const std::array reused{load(1u,3u),unload(1u,3u),load(1u,3u)};
    const std::array reversed{load(1u,4u),unload(1u,4u),load(1u,3u)};
    const auto check=[&](auto sequence,e expected)
    {
        const auto outcome=a::observe_execution_residency(bindings,sequence,true);
        return !outcome && outcome.error()==expected;
    };
    if (!check(implicit_replace,e::invalid_transition) ||
        !check(stale_unload,e::invalid_transition) ||
        !check(reused,e::invalid_transition) || !check(reversed,e::invalid_transition) ||
        !check(std::array{load(99u,1u)},e::invalid_event) ||
        !check(std::array{a::s_residency_event{k::capture,1u,3u,{}}},e::invalid_event))
    {
        return 5;
    }
    const auto incomplete=a::observe_execution_residency(bindings,events,false);
    const std::array duplicate{bindings[0],bindings[0]};
    const auto duplicated=a::observe_execution_residency(duplicate,{},true);
    auto wrap=bindings;
    wrap[0].base=0xfffffff0u;
    const auto wrapped=a::observe_execution_residency(wrap,{},true);
    if (incomplete || incomplete.error()!=e::incomplete_lifecycle ||
        duplicated || duplicated.error()!=e::invalid_binding ||
        wrapped || wrapped.error()!=e::invalid_binding)
    {
        return 6;
    }
    // Charge aggregate capture bytes even when the named image is absent.
    const std::vector<std::uint8_t> large(1048576u);
    const std::vector<a::s_residency_event> over_budget(17u,
        capture(99u,1u,{0u,0u,large}));
    if (!check(over_budget,e::work_limit))
    {
        return 7;
    }
    return 0;
}
