#include <ee_reference/cop0_tlb_fields.hpp>

#include <array>
#include <bit>
#include <cstdint>
#include <iostream>

using u32=std::uint32_t;
struct s_adapter
{
    struct
    {
        struct
        {
            u32 EntryHi, Index;
        } n;
    } CP0;
};
static s_adapter cpuRegs{};
#include "cop0.inc"

namespace ee=ee_reference;
using k=ee::e_spec_tlb_probe;

int main()
{
    static_assert(std::endian::native==std::endian::little);
    static_assert(sizeof(tlbs)==16u);
    static_assert(sizeof(PageMask_t)==4u && sizeof(EntryHi_t)==4u && sizeof(EntryLo_t)==4u);
    // Check actual compiler bitfield interpretation of the upstream
    // entry structures before using any of the synthetic table inputs.
    tlbs layout{};
    layout.PageMask.UL=3u<<13u;
    layout.EntryHi.UL=0x40002012u;
    layout.EntryLo0.UL=0x8000001fu;
    layout.EntryLo1.UL=0x1fu;
    if (layout.Mask()!=3u || layout.EntryHi.ASID!=0x12u ||
        layout.EntryHi.VPN2!=0x20001u || layout.VPN2()!=0x40000000u ||
        !layout.isSPR() || !layout.isGlobal())
    {
        return 1;
    }
    std::array<ee::s_spec_tlb_entry,48> entries{};
    const auto init=[&]()
    {
        for (unsigned i=0u;i<entries.size();++i)
        {
            entries[i]={0xe0000000u+i*0x2000u,0u,0u,0u};
        }
    };
    const auto execute=[&](u32 query)
    {
        for (unsigned i=0u;i<entries.size();++i)
        {
            tlb[i].PageMask.UL=entries[i].mask<<13u;
            tlb[i].EntryHi.UL=entries[i].entry_hi;
            tlb[i].EntryLo0.UL=entries[i].entry_lo0;
            tlb[i].EntryLo1.UL=entries[i].entry_lo1;
        }
        cpuRegs.CP0.n.EntryHi=query;
        cpuRegs.CP0.n.Index=0x12345678u;
        TLBP();
        return cpuRegs.CP0.n.Index;
    };
    unsigned cases=0u,compared=0u,differences=0u;
    for (const auto mask:{0u,3u,15u,63u,255u,1023u,4095u})
    {
        const auto page=ee::specified_tlb_page_bytes(mask);
        for (const auto base:{0u,0x02000000u,0x40000000u})
        {
            for (const auto slot:{0u,17u,47u})
            {
                for (unsigned globals=0u;globals<4u;++globals)
                {
                    for (const auto permission:{0u,6u})
                    {
                        init();
                        entries[slot]={base|0x12u,0x18u|permission|(globals&1u),
                            0x18u|permission|(globals>>1u),mask};
                        for (const auto asid:{0x12u,0x13u})
                        {
                            // TLBP EntryHi is a VPN2/ASID register, not
                            // a byte address with arbitrary page offsets.
                            for (const auto offset:{0u,0x2000u,page,2u*page})
                            {
                                const auto query=((base+offset)&~0x1fffu)|asid;
                                const auto reference=ee::specified_tlb_probe(entries,query);
                                const auto actual=execute(query);
                                if (reference.kind!=k::hit && reference.kind!=k::miss)
                                {
                                    return 2;
                                }
                                const bool match=((actual^reference.index_value)&reference.index_known_mask)==0u;
                                ++cases;
                                ++compared;
                                if (!match)
                                {
                                    ++differences;
                                }
                                std::cout<<"{\"case\":"<<cases-1u<<",\"kind\":\"ordinary\",\"slot\":"<<slot
                                    <<",\"entry_hi\":"<<entries[slot].entry_hi<<",\"lo0\":"<<entries[slot].entry_lo0
                                    <<",\"lo1\":"<<entries[slot].entry_lo1<<",\"mask\":"<<mask
                                    <<",\"query\":"<<query<<",\"offset\":"<<offset
                                    <<",\"expected\":"<<reference.index_value<<",\"known_mask\":"<<reference.index_known_mask
                                    <<",\"actual\":"<<actual<<",\"match\":"<<match<<"}\n";
                            }
                        }
                    }
                }
            }
        }
    }
    // Scratchpad probe is outside the primary ordinary-probe contract.
    // Keep the peer result raw, without asserting a hardware expectation.
    for (const auto base:{0u,0x70000000u})
    {
        for (const auto slot:{0u,47u})
        {
            for (const auto asid:{0x12u,0x13u})
            {
                for (const auto offset:{0u,0x2000u,0x4000u})
                {
                    init();
                    entries[slot]={base|0x12u,0x8000001eu,0x1eu,0u};
                    const auto query=(base+offset)|asid;
                    const auto reference=ee::specified_tlb_probe(entries,query);
                    if (reference.kind!=k::unspecified)
                    {
                        return 3;
                    }
                    const auto actual=execute(query);
                    ++cases;
                    std::cout<<"{\"case\":"<<cases-1u<<",\"kind\":\"scratchpad_observation\",\"slot\":"<<slot
                        <<",\"entry_hi\":"<<entries[slot].entry_hi<<",\"lo0\":"<<entries[slot].entry_lo0
                        <<",\"lo1\":"<<entries[slot].entry_lo1<<",\"mask\":0,\"query\":"<<query
                        <<",\"actual\":"<<actual<<"}\n";
                }
            }
        }
    }
    std::cout<<"{\"cases\":"<<cases<<",\"compared\":"<<compared
        <<",\"differences\":"<<differences<<",\"scratchpad\":"<<cases-compared<<"}\n";
    return 0;
}
