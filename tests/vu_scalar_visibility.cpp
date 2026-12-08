#include <ee_reference/vu_local_execution.hpp>

#include <algorithm>
#include <array>

namespace ee = ee_reference;
using qop = ee::e_vu_q_lower;

namespace
{
// Independent absolute-cycle timeline for already-issued scalar results.
// Distinguish T-stage sampling from publication during the issue cycle.
constexpr std::uint32_t old_q=0x3f800000u,new_q=0x40000000u;
constexpr std::uint32_t old_p=0x40400000u,new_p=0x40800000u;
constexpr std::uint32_t next_q=0x40a00000u,next_p=0x40c00000u;

bool check(unsigned q_remaining,unsigned p_remaining,unsigned vf_remaining,
    unsigned vi_remaining,unsigned other,unsigned mode)
{
    ee::s_vu_pair_clock clock{};
    clock.external.q.q=old_q;
    clock.external.p.p=old_p;
    if (q_remaining)
    {
        clock.external.q.pending=ee::s_vu_fdiv_result{new_q,false,false,13u};
        clock.external.q.remaining=q_remaining;
    }
    if (p_remaining)
    {
        clock.external.p.pending=ee::s_vu_efu_result{new_p,18u,true};
        clock.external.p.remaining=p_remaining;
    }
    clock.vf_remaining[1][0]=vf_remaining;
    clock.vi_remaining[2]=vi_remaining;
    ee::s_vu_pair_dependencies effects{};
    effects.upper_reads[1]=8u;
    effects.vi_reads=1u<<2u;

    const auto q=mode==1u?qop::waitq:mode==3u?qop::div:qop::other;
    const bool waitp=mode==2u;
    const bool produce_p=mode==4u;
    const auto efu=produce_p?std::optional<ee::s_vu_efu_result>{{next_p,12u,true}}:
        std::nullopt;
    const auto result=ee::issue_vu_pair_clock(clock,effects,q,
        0x41200000u,0x40000000u,efu,waitp,true,other);

    // Search for the earliest T coordinate satisfying each independent
    // reservation. EFU admission is one cycle earlier than publication.
    unsigned t=0u;
    for (;t<32u;++t)
    {
        if (t>=other && t>=vf_remaining && t>=vi_remaining &&
            ((mode!=1u && mode!=3u) || t>=q_remaining) &&
            ((mode!=2u && mode!=4u) || t+1u>=p_remaining))
        {
            break;
        }
    }
    const auto sample=[](unsigned remaining,unsigned at,std::uint32_t previous,
        std::uint32_t pending)
    {
        return remaining!=0u && remaining<=at?pending:previous;
    };
    const auto elapsed=t+1u;
    const auto left=[elapsed](unsigned remaining)
    {
        return remaining>elapsed?remaining-elapsed:0u;
    };
    const unsigned expected_q=mode==3u?6u:left(q_remaining);
    const unsigned expected_p=produce_p?11u:left(p_remaining);
    const auto& after_q=clock.external.q;
    const auto& after_p=clock.external.p;
    return result && result->stall==t &&
        result->q==sample(q_remaining,t,old_q,new_q) &&
        result->p==sample(p_remaining,t,old_p,new_p) &&
        after_q.q==sample(q_remaining,elapsed,old_q,new_q) &&
        after_p.p==sample(p_remaining,elapsed,old_p,new_p) &&
        after_q.remaining==expected_q && after_p.remaining==expected_p &&
        after_q.pending.has_value()==(expected_q!=0u) &&
        after_p.pending.has_value()==(expected_p!=0u) && !after_p.retiring &&
        (!after_q.pending || after_q.pending->bits==(mode==3u?next_q:new_q)) &&
        (!after_p.pending || after_p.pending->bits==(produce_p?next_p:new_p)) &&
        clock.vf_remaining[1][0]==left(vf_remaining) &&
        clock.vi_remaining[2]==left(vi_remaining);
}
}

int main()
{
    // 14 * 15 * 5 * 5 * 4 * 5 = 105000 bounded clock snapshots.
    for (unsigned q=0u;q<=13u;++q)
    {
        for (unsigned p=0u;p<=14u;++p)
        {
            for (unsigned vf=0u;vf<=4u;++vf)
            {
                for (unsigned vi=0u;vi<=4u;++vi)
                {
                    for (unsigned other:{0u,1u,7u,14u})
                    {
                        for (unsigned mode=0u;mode<5u;++mode)
                        {
                            if (!check(q,p,vf,vi,other,mode))
                            {
                                return 1;
                            }
                        }
                    }
                }
            }
        }
    }

    // Invalid simultaneous lower operations must not retire older state,
    // including when an externally supplied hazard would advance time.
    ee::s_vu_pair_clock clock{};
    clock.external.q.pending=ee::s_vu_fdiv_result{new_q,false,false,7u};
    clock.external.q.remaining=3u;
    clock.external.p.pending=ee::s_vu_efu_result{new_p,12u,true};
    clock.external.p.remaining=4u;
    clock.vf_remaining[1][0]=2u;
    ee::s_vu_pair_dependencies effects{};
    effects.upper_reads[1]=8u;
    const auto invalid=ee::issue_vu_pair_clock(clock,effects,qop::waitq,
        0u,0u,{},true,true,20u);
    const auto wrong_unit=ee::issue_vu_pair_clock(clock,effects,qop::other,
        0u,0u,{},true,false,20u);
    if (invalid || wrong_unit || clock.external.q.remaining!=3u ||
        clock.external.p.remaining!=4u || clock.vf_remaining[1][0]!=2u ||
        !clock.external.q.pending || !clock.external.p.pending)
    {
        return 2;
    }
    return 0;
}
