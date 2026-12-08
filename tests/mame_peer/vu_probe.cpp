#include <ee_reference/primary_vu_dependencies.hpp>

#include <bit>
#include <cstdint>
#include <iostream>
#include <iterator>
#include "ps2vupipeline.h"

namespace ee = ee_reference;

int main()
{
    using bank = ee::e_primary_vu_bank;
    using producer = ee::e_primary_vu_producer;
    using dependency = ee::e_primary_vu_dependency;
    std::size_t checks=0u;
    bool passed=true;
    const auto publication=ee::primary_vu_publication(ee::e_primary_vu_publication::fmac);
    if (!publication)
    {
        return 1;
    }
    for (unsigned dest=0u;dest<3u;++dest)
    {
        for (unsigned src=0u;src<3u;++src)
        {
            for (unsigned mask=0u;mask<16u;++mask)
            {
                for (unsigned read=0u;read<16u;++read)
                {
                    ps2vu::pipeline pipe;
                    pipe.cycle=5u;
                    pipe.enqueue(dest,mask);
                    const auto primary=ee::primary_vu_dependency(false,false,
                        {bank::vf,dest,mask},{bank::vf,src,read},producer::fmac,false);
                    const auto expected=5u+(dest!=0u && src==dest && (mask&read)!=0u?
                        publication->t_to_ordinary_operand:0u);
                    const auto observed=pipe.ready(src,read);
                    const bool ok=observed==expected &&
                        (primary==dependency::wait_writeback)==(expected>5u);
                    passed=passed&&ok;
                    ++checks;
                    std::cout << "{\"case\":\"raw\",\"dest\":" << dest
                        << ",\"src\":" << src << ",\"mask\":" << mask
                        << ",\"read\":" << read << ",\"expected\":" << expected
                        << ",\"observed\":" << observed << ",\"passed\":" << (ok?"true":"false") << "}\n";
                }
            }
        }
    }
    for (unsigned mask=0u;mask<16u;++mask)
    {
        ps2vu::pipeline pipe;
        float vf[32][4]{},acc[4]{},q=0.0f;
        std::uint32_t sf=0u,mf=0u;
        constexpr float left[]{1.0f,-3.0f,2.0f,-5.0f};
        constexpr float right[]{2.0f,1.0f,-2.0f,4.0f};
        for (unsigned lane=0u;lane<4u;++lane)
        {
            vf[1][lane]=left[lane];
            vf[2][lane]=right[lane];
            vf[3][lane]=99.0f;
        }
        const auto word=(mask<<21u)|(2u<<16u)|(1u<<11u)|(3u<<6u)|0x28u;
        const auto decoded=ps2vu::decode_fmac(word,false);
        bool ok=decoded.arithmetic==ps2vu::fmac_op::operation::add &&
            decoded.fs==1u && decoded.ft==2u && decoded.fd==3u &&
            decoded.fs_mask==mask && decoded.ft_mask==mask;
        pipe.fmac(decoded,vf,acc,q);
        pipe.cycle=3u;pipe.retire(vf,sf,mf,q);
        for (unsigned lane=0u;lane<4u;++lane)
        {
            ok=ok&&vf[3][lane]==99.0f;
        }
        pipe.cycle=4u;pipe.retire(vf,sf,mf,q);
        for (unsigned lane=0u;lane<4u;++lane)
        {
            const auto expected=(mask&(8u>>lane))?left[lane]+right[lane]:99.0f;
            const auto observed=vf[3][lane];
            const bool lane_ok=observed==expected;
            ok=ok&&lane_ok;
            std::cout << "{\"case\":\"add\",\"mask\":" << mask << ",\"lane\":" << lane
                << ",\"expected_bits\":" << std::bit_cast<std::uint32_t>(expected)
                << ",\"observed_bits\":" << std::bit_cast<std::uint32_t>(observed)
                << ",\"passed\":" << (lane_ok?"true":"false") << "}\n";
            ++checks;
        }
        passed=passed&&ok&&pipe.count==0u;
    }
    ps2vu::pipeline pipe;
    float vf[32][4]{},q=1.0f;
    std::uint32_t sf=0u,mf=0u,vi[32]{};
    pipe.q_due=7u;pipe.q_value=0x40000000u;pipe.q_flags=0u;
    pipe.vi_due[1]=4u;pipe.vi_value[1]=123u;
    for (unsigned cycle=0u;cycle<=8u;++cycle)
    {
        pipe.cycle=cycle;
        pipe.retire(vf,sf,mf,q,vi);
        const auto expected_vi=cycle<4u?0u:123u;
        const auto expected_q=cycle<7u?0x3f800000u:0x40000000u;
        const auto observed_q=std::bit_cast<std::uint32_t>(q);
        const bool ok=vi[1]==expected_vi && observed_q==expected_q;
        passed=passed&&ok;
        ++checks;
        std::cout << "{\"case\":\"due\",\"cycle\":" << cycle << ",\"expected_vi\":" << expected_vi
            << ",\"observed_vi\":" << vi[1] << ",\"expected_q\":" << expected_q
            << ",\"observed_q\":" << observed_q << ",\"passed\":" << (ok?"true":"false") << "}\n";
    }
    std::cout << "{\"case\":\"summary\",\"checks\":" << checks
        << ",\"passed\":" << (passed?"true":"false") << "}\n";
    return passed?0:2;
}
