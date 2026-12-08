#include <ee_reference/ee_index_guard.hpp>

namespace a = ee_reference::analysis;
using e = a::e_guard_delay_effect;

int main()
{
    constexpr std::uint32_t pc=0x1000u;
    constexpr std::array ops{4u,5u,20u,21u};
    constexpr std::array bounds{1u,7u,32767u};
    constexpr std::array delays{0u,0x24840001u,0x34a50001u,0x00802021u};
    constexpr std::array effects{e::preserves_index,e::writes_index,
        e::preserves_index,e::unknown};
    for (const auto op:ops)
    {
        for (const auto bound:bounds)
        {
            for (unsigned order=0;order<2u;++order)
            {
                for (std::size_t i=0;i<delays.size();++i)
                {
                    const auto compare=0x2c880000u|bound; // sltiu t0,a0,bound
                    const auto branch=(op<<26u)|(order==0u?0x01000000u:0x00080000u)|4u;
                    const auto result=a::observe_ee_index_guard(pc,{compare,branch,delays[i]});
                    const bool success_taken=(op&1u)!=0u;
                    const bool success_executes=success_taken || op<20u;
                    const bool failure_executes=!success_taken || op<20u;
                    if (!result || result->bound!=bound || result->index_register!=4u ||
                        result->flag_register!=8u || result->branch_pc!=pc+4u ||
                        result->delay_pc!=pc+8u || result->success.taken!=success_taken ||
                        result->failure.taken==success_taken ||
                        result->success.target!=(success_taken?pc+24u:pc+12u) ||
                        result->failure.target!=(success_taken?pc+12u:pc+24u) ||
                        result->success.executes_delay!=success_executes ||
                        result->failure.executes_delay!=failure_executes ||
                        result->success.delay_effect!=(success_executes?effects[i]:e::annulled) ||
                        result->failure.delay_effect!=(failure_executes?effects[i]:e::annulled))
                    {
                        return 1;
                    }
                }
            }
        }
    }
    constexpr std::array good{0x2c880007u,0x15000001u,0u};
    const auto equal_targets=a::observe_ee_index_guard(pc,good);
    if (!equal_targets || equal_targets->success.target!=equal_targets->failure.target ||
        !equal_targets->success.taken || equal_targets->failure.taken)
    {
        return 2;
    }
    constexpr std::array negative{0x2c880000u,0x2c888000u,0x2c88ffffu,
        0x2c800007u,0x2c080007u,0x2c840007u,0x28880007u};
    for (const auto word:negative)
    {
        if (a::observe_ee_index_guard(pc,{word,good[1],0u}))
        {
            return 3;
        }
    }
    constexpr std::array bad_branch{0x15090001u,0x15200001u,0x19000001u,0u};
    for (const auto word:bad_branch)
    {
        if (a::observe_ee_index_guard(pc,{good[0],word,0u}))
        {
            return 4;
        }
    }
    if (a::observe_ee_index_guard(2u,good) ||
        a::observe_ee_index_guard(0xfffffff4u,good) ||
        a::observe_ee_index_guard(0u,{good[0],0x1500fffdu,0u}) ||
        a::observe_ee_index_guard(0xfffffff0u,{good[0],0x15000004u,0u}))
    {
        return 5;
    }
    const auto backward=a::observe_ee_index_guard(pc,{good[0],0x1500fffeu,0u});
    if (!backward || backward->success.target!=pc)
    {
        return 6;
    }
    return 0;
}
