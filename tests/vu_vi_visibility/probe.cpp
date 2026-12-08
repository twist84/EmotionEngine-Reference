#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>

using u32 = std::uint32_t;
using s32 = std::int32_t;
using s16 = std::int16_t;
using u16 = std::uint16_t;

// Minimal adapter for actual isolated handlers; not the upstream clock.
union s_vi
{
    u32 UL;
    s32 SL;
    u16 US[2];
    s16 SS[2];
};

struct VURegs
{
    std::array<s_vi,32> VI{};
    u32 code{},VIBackupCycles{},VIRegNumber{},VIOldValue{};
    u32 branch{},branchpc{},delaybranchpc{};
    bool takedelaybranch{};
};

constexpr unsigned REG_TPC=26u;
VURegs VU1;
#define __fi inline
#define __ri inline
#include "vi_handlers.inc"

namespace
{
void advance(VURegs& state,unsigned elapsed)
{
    state.VIBackupCycles-=std::min(state.VIBackupCycles,elapsed);
}

void add(VURegs& state,unsigned dest,unsigned source,unsigned imm)
{
    state.code=(dest<<16u)|(source<<11u)|(imm<<6u);
    _vuIADDI(&state);
}

bool branch(VURegs& state,unsigned kind,unsigned source,unsigned target)
{
    state.branch=0u;
    state.code=(target<<16u)|(source<<11u)|1u;
    switch (kind)
    {
    case 0: _vuIBEQ(&state); break;
    case 1: _vuIBNE(&state); break;
    case 2: _vuIBGEZ(&state); break;
    case 3: _vuIBGTZ(&state); break;
    case 4: _vuIBLEZ(&state); break;
    case 5: _vuIBLTZ(&state); break;
    default: return false;
    }
    return state.branch==2u;
}

bool predicate(unsigned kind,u16 lhs,u16 rhs)
{
    switch (kind)
    {
    case 0: return lhs==rhs;
    case 1: return lhs!=rhs;
    case 2: return lhs<0x8000u;
    case 3: return lhs!=0u && lhs<0x8000u;
    case 4: return lhs==0u || lhs>=0x8000u;
    case 5: return lhs>=0x8000u;
    default: return false;
    }
}

bool probe(unsigned initial,unsigned shape,unsigned elapsed,unsigned kind,unsigned source,unsigned target)
{
    VURegs state{};
    state.VI[1].UL=initial;
    state.VI[REG_TPC].UL=0x100u;
    add(state,1u,1u,1u);
    advance(state,1u);
    if (shape==1u)
    {
        add(state,1u,1u,1u);
    }
    else if (shape==2u)
    {
        add(state,2u,2u,1u);
    }
    advance(state,elapsed);
    const auto current1=static_cast<u16>(initial+(shape==1u?2u:1u));
    const auto current2=static_cast<u16>(shape==2u?1u:0u);
    const unsigned duration=shape==0u?1u:2u;
    const auto remaining=elapsed<duration?duration-elapsed:0u;
    const auto expected_read=[&](unsigned reg)->u16
    {
        if (reg==0u)
        {
            return 0u;
        }
        if (reg==1u)
        {
            return remaining && shape!=2u?static_cast<u16>(initial):current1;
        }
        return remaining && shape==2u?0u:current2;
    };
    const auto expected=predicate(kind,expected_read(source),expected_read(target));
    const auto actual=branch(state,kind,source,target);
    const auto valid=actual==expected && state.VI[1].US[0]==current1 &&
        state.VI[2].US[0]==current2 && state.VIBackupCycles==remaining &&
        state.VIRegNumber==(shape==2u?2u:1u) &&
        state.VIOldValue==(shape==2u?0u:initial) && (!actual || state.branchpc==0x108u);
    std::cout<<"{\"initial\":"<<initial<<",\"shape\":"<<shape
        <<",\"elapsed\":"<<elapsed<<",\"kind\":"<<kind
        <<",\"source\":"<<source<<",\"target\":"<<target
        <<",\"vi1\":"<<state.VI[1].US[0]<<",\"vi2\":"<<state.VI[2].US[0]
        <<",\"backup_cycles\":"<<state.VIBackupCycles
        <<",\"backup_reg\":"<<state.VIRegNumber
        <<",\"backup_value\":"<<state.VIOldValue
        <<",\"branch\":"<<actual<<",\"expected\":"<<expected
        <<",\"match\":"<<valid<<"}\n";
    return valid;
}
}

int main()
{
    unsigned count=0u,failed=0u;
    for (unsigned initial:{0u,1u,0x7fffu,0x8000u,0xfffeu,0xffffu})
    {
        for (unsigned shape=0u;shape<3u;++shape)
        {
            for (unsigned elapsed=0u;elapsed<4u;++elapsed)
            {
                for (unsigned kind=0u;kind<6u;++kind)
                {
                    for (unsigned source=0u;source<3u;++source)
                    {
                        for (unsigned target=0u;target<(kind<2u?3u:1u);++target)
                        {
                            ++count;
                            if (!probe(initial,shape,elapsed,kind,source,target))
                            {
                                ++failed;
                            }
                        }
                    }
                }
            }
        }
    }
    VURegs state{};
    state.VI[1].UL=6u;
    state.VI[REG_TPC].UL=0x10u;
    add(state,1u,1u,1u);
    advance(state,1u);
    state.code=1u<<11u;
    _vuJR(&state);
    const auto jr=state.branchpc;
    state.branch=0u;
    state.code=(1u<<16u)|(1u<<11u);
    _vuJALR(&state);
    const auto jalr=state.branchpc;
    const auto link=state.VI[1].US[0];
    const bool indirect=jr==56u && jalr==56u && link==3u;
    std::cout<<"{\"jr\":"<<jr<<",\"jalr\":"<<jalr<<",\"link\":"<<link
        <<",\"match\":"<<indirect<<"}\n";
    std::cout<<"{\"conditional_cases\":"<<count<<",\"failed\":"<<failed
        <<",\"indirect_match\":"<<indirect<<"}\n";
    return failed==0u && indirect?0:1;
}
