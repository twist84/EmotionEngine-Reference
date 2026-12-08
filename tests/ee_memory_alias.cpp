#include <ee_reference/ee_memory_alias.hpp>

namespace a = ee_reference::analysis;
namespace ee = ee_reference;
using k = a::e_ee_alias_kind;
using s = a::e_ee_alias_storage;

int main()
{
    a::s_ee_alias_context context{0u,3u,7u,{},true,0x02000000u};
    const auto direct=a::observe_ee_memory_alias(context,{0x80000100u,16u,true},
        {0xa000010cu,8u,false});
    if (direct.kind!=k::read_after_write || direct.earlier_mask!=0xf000u ||
        direct.later_mask!=0x000fu || direct.earlier[0].offset!=0x100u ||
        direct.earlier[0].translation->cache_mode!=3u ||
        direct.later[0].translation->cache_mode!=2u)
    {
        return 1;
    }

    // Distinct virtual page pairs alias one physical page. The first
    // pair's odd half is deliberately noncontiguous in physical RAM.
    constexpr std::array entries{
        ee::s_spec_tlb_entry{0x00004007u,0x0000005eu,0x0000011eu,0u},
        ee::s_spec_tlb_entry{0x00008007u,0x0000005eu,0x0000015eu,0u},
        ee::s_spec_tlb_entry{0x70000007u,0x80000006u,0x00000006u,0u}};
    context.entries=entries;
    const auto mapped=a::observe_ee_memory_alias(context,{0x4ffcu,8u,true},
        {0x80001000u,4u,false});
    const auto odd=a::observe_ee_memory_alias(context,{0x4ffcu,8u,true},
        {0xa0004000u,4u,false});
    const auto synonym=a::observe_ee_memory_alias(context,{0x4004u,4u,false},
        {0x8004u,4u,true});
    if (mapped.kind!=k::disjoint || odd.kind!=k::read_after_write ||
        odd.earlier_mask!=0xf0u || odd.later_mask!=0xfu ||
        odd.earlier[3].offset!=0x1fffu || odd.earlier[4].offset!=0x4000u ||
        synonym.kind!=k::write_after_read || synonym.earlier_mask!=0xfu)
    {
        return 2;
    }
    const auto scratch=a::observe_ee_memory_alias(context,{0x70000000u,4u,true},
        {0xa0000000u,4u,true});
    const auto same_scratch=a::observe_ee_memory_alias(context,{0x70000000u,8u,true},
        {0x70000004u,4u,true});
    if (scratch.kind!=k::disjoint || scratch.earlier[0].storage!=s::scratchpad ||
        scratch.later[0].storage!=s::ram || scratch.earlier[0].offset!=0u ||
        same_scratch.kind!=k::write_after_write || same_scratch.earlier_mask!=0xf0u)
    {
        return 3;
    }
    auto changed=entries;
    changed[0].entry_lo1&=~4u;
    context.entries=changed;
    const auto fault=a::observe_ee_memory_alias(context,{0x4ffcu,8u,true},
        {0xa0004000u,4u,false});
    if (fault.kind!=k::unresolved || fault.earlier_mask ||
        fault.earlier[3].offset!=0x1fffu ||
        fault.earlier[4].translation->kind!=ee::e_spec_translation::modified)
    {
        return 4;
    }
    context.entries=entries;
    context.complete_tlb=false;
    const auto incomplete=a::observe_ee_memory_alias(context,{0x4000u,4u,false},
        {0xa0001000u,4u,true});
    const auto mmio=a::observe_ee_memory_alias(context,{0xb0000000u,4u,false},
        {0xb0000000u,4u,true});
    const auto unknown=a::observe_ee_memory_alias(context,{{},4u,false},
        {0xa0001000u,4u,true});
    if (incomplete.kind!=k::unresolved || incomplete.earlier[0].translation ||
        mmio.kind!=k::unresolved || mmio.earlier_mask ||
        mmio.earlier[0].translation->physical!=0x10000000u ||
        unknown.kind!=k::unresolved || unknown.later[0].offset!=0x1000u)
    {
        return 5;
    }
    if (a::observe_ee_memory_alias(context,{0xffffffffu,2u,false},{0u,1u,false}).kind!=k::invalid ||
        a::observe_ee_memory_alias(context,{0u,0u,false},{0u,1u,false}).kind!=k::invalid ||
        a::observe_ee_memory_alias(context,{0u,17u,false},{0u,1u,false}).kind!=k::invalid)
    {
        return 6;
    }

    // Independent set-membership oracle over all offsets/widths in a
    // small direct-mapped region, with both read/write orientations.
    for (unsigned x=0u;x<8u;++x)
    {
        for (unsigned y=0u;y<8u;++y)
        {
            for (unsigned n=1u;n<=16u;++n)
            {
                for (unsigned m=1u;m<=16u;++m)
                {
                    unsigned am=0u,bm=0u;
                    for (unsigned p=x;p<x+n;++p)
                    {
                        if (p>=y && p<y+m)
                        {
                            am|=1u<<(p-x);
                            bm|=1u<<(p-y);
                        }
                    }
                    for (unsigned mode=0u;mode<4u;++mode)
                    {
                        const auto result=a::observe_ee_memory_alias(context,
                            {0x80000000u+x,n,(mode&1u)!=0u},
                            {0xa0000000u+y,m,(mode&2u)!=0u});
                        constexpr std::array overlap{k::read_only_overlap,k::read_after_write,
                            k::write_after_read,k::write_after_write};
                        if (result.kind!=(am==0u?k::disjoint:overlap[mode]) ||
                            result.earlier_mask!=am || result.later_mask!=bm)
                        {
                            return 7;
                        }
                    }
                }
            }
        }
    }
    return 0;
}
