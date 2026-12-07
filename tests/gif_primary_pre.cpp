#include <ee_reference/gif_primary_pre.hpp>

#include <array>

namespace d=ee_reference::devices;

namespace
{
void put(std::span<std::uint8_t> bytes,std::uint64_t word)
{
    for (unsigned i=0u;i<8u;++i)
    {
        bytes[i]=static_cast<std::uint8_t>(word>>(8u*i));
    }
}

constexpr std::uint64_t tag(unsigned format,unsigned loops,unsigned nreg,bool pre,bool eop)
{
    return loops | (eop?0x8000ull:0ull) | (pre?(1ull<<46u):0ull) |
        (0x5a5ull<<47u) | (std::uint64_t{format}<<58u) | (std::uint64_t{nreg}<<60u);
}

bool same_event(const d::s_gif_event& a,const d::s_gif_event& b)
{
    return a.kind==b.kind && a.path==b.path && a.descriptor==b.descriptor &&
        a.byte_offset==b.byte_offset && a.low==b.low && a.high==b.high;
}
}

int main()
{
    using kind=d::e_gif_event;
    using boundary=d::e_gif_boundary;
    using error=d::e_gif_batch_error;
    std::array<std::uint8_t,16u*17u> bytes{};
    // 3 paths x 4 formats x 2 loop counts x 2 register counts x
    // 2 PRE bits x 2 EOP bits x 2 boundary policies.
    for (unsigned path=1u;path<=3u;++path)
    {
        for (unsigned format=0u;format<4u;++format)
        {
            for (unsigned loops=0u;loops<2u;++loops)
            {
                for (const unsigned nreg : {0u,1u})
                {
                    for (const bool pre : {false,true})
                    {
                        for (const bool eop : {false,true})
                        {
                            for (const auto mode : {boundary::tag,boundary::eop})
                            {
                                const auto raw=tag(format,loops,nreg,pre,eop);
                                put(bytes,raw);
                                const auto count=d::specified_gif_tag({raw,0u}).payload_qwords+1u;
                                const std::array<d::s_gif_segment,1> segments{{
                                    {path,std::span(bytes).first(count*16u)}}};
                                const auto legacy=d::plan_gif_batch({},segments,mode);
                                const auto primary=d::plan_gif_batch_primary_pre({},segments,mode);
                                const bool suppress=format==0u && loops==0u && pre;
                                if (!legacy || !primary || legacy->before!=primary->before ||
                                    legacy->after!=primary->after || legacy->bytes!=primary->bytes ||
                                    legacy->events.size()!=primary->events.size()+(suppress?1u:0u))
                                {
                                    return 1;
                                }
                                std::size_t n=0u;
                                unsigned primitives=0u;
                                for (const auto& event : legacy->events)
                                {
                                    if (suppress && event.kind==kind::primitive)
                                    {
                                        continue;
                                    }
                                    if (n>=primary->events.size() ||
                                        !same_event(event,primary->events[n++]))
                                    {
                                        return 2;
                                    }
                                    primitives+=event.kind==kind::primitive?1u:0u;
                                }
                                if (primitives!=(format==0u && loops!=0u && pre?1u:0u) ||
                                    n!=primary->events.size() ||
                                    primary->after.paths[path-1u].packet_open==eop ||
                                    primary->after.paths[path-1u].active)
                                {
                                    return 3;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    // A zero-loop tag, a nonempty tag, its payload, and a zero-loop
    // terminal tag. Only the two zero-loop PRE events disappear.
    put(bytes,tag(0u,0u,1u,true,false));
    put(std::span(bytes).subspan(16u),tag(0u,1u,1u,true,false));
    put(std::span(bytes).subspan(48u),tag(0u,0u,1u,true,true));
    const std::array<d::s_gif_segment,1> first{{{3u,std::span(bytes).first(32u)}}};
    const std::array<d::s_gif_segment,1> rest{{{3u,std::span(bytes).subspan(32u,32u)}}};
    const auto prefix=d::plan_gif_batch_primary_pre({},first,boundary::eop);
    if (!prefix || prefix->events.size()!=3u || prefix->events.back().kind!=kind::primitive ||
        !prefix->after.paths[2].active)
    {
        return 4;
    }
    const auto suffix=d::plan_gif_batch_primary_pre(prefix->after,rest,boundary::eop);
    if (!suffix || suffix->events.size()!=3u || suffix->events[0].kind!=kind::packed ||
        suffix->events[1].kind!=kind::tag || suffix->events[2].kind!=kind::packet_end ||
        suffix->after.paths[2].packet_open ||
        d::project_gif_acceptance(*suffix,prefix->after,false)!=prefix->after ||
        d::project_gif_acceptance(*suffix,prefix->after,true)!=suffix->after ||
        d::project_gif_acceptance(*suffix,{},true))
    {
        return 5;
    }
    d::s_gif_context masked{};
    masked.path3_masked=true;
    const auto blocked=d::plan_gif_batch_primary_pre(masked,first);
    const auto limited=d::plan_gif_batch_primary_pre({},first,boundary::tag,1u);
    const std::array<d::s_gif_segment,1> bad{{{0u,std::span(bytes).first(16u)}}};
    const auto malformed=d::plan_gif_batch_primary_pre({},bad);
    if (blocked || blocked.error()!=error::path3_masked || limited ||
        limited.error()!=error::limit || malformed || malformed.error()!=error::invalid_segment)
    {
        return 6;
    }
    return 0;
}
