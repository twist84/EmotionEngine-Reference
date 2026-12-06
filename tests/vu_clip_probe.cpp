#include <ee_reference/vu_micro_execution.hpp>

#include <iomanip>
#include <iostream>

namespace ee = ee_reference;

namespace
{
constexpr unsigned nop = 0x2ffu;
constexpr unsigned lower_nop = 0x8000033cu;
constexpr auto unit = ee::e_vu_unit::vu0;

constexpr unsigned clip(unsigned fs,unsigned ft)
{
    return 0x01c001ffu | (fs<<11u) | (ft<<16u);
}

constexpr unsigned fcget(unsigned it)
{
    return 0x38000000u | (it<<16u);
}

struct s_fixture
{
    ee::s_vu_micro_state state{};
    std::array<ee::s_vu_vector,256> memory{};

    bool pair(unsigned upper = nop,unsigned lower = lower_nop)
    {
        const auto issued = ee::execute_vu_micro_pair(state,memory,unit,lower,upper);
        return issued && issued->stall == 0;
    }

    void print(unsigned first,unsigned last) const
    {
        for (unsigned reg = first; reg <= last; ++reg)
        {
            std::cout << std::hex << std::setw(4) << std::setfill('0')
                << state.timed.registers.read_vi(reg) << '\n';
        }
    }
};

constexpr std::array<ee::s_vu_vector,9> inputs{{
    {0x40000000u,0x40000000u,0x40000000u,0x40000000u},
    {0xc0000000u,0xc0000000u,0xc0000000u,0xc0000000u},
    {0x40000000u,0xc0000000u,0x40000000u,0xc0000000u},
    {0xc0000000u,0x40000000u,0xc0000000u,0x40000000u},
    {0,0,0,0},
    {0x80000000u,0x80000000u,0x80000000u,0x80000000u},
    {0xbf800000u,0xbf800000u,0xbf800000u,0xbf800000u},
    {0x7fffffffu,0x7fffffffu,0x7fffffffu,0x7fffffffu},
    {0xffffffffu,0xffffffffu,0xffffffffu,0xffffffffu}
}};
}

int main()
{
    // Prepared VF snapshots replace the historical loading prologue.
    // Reconstruct the exact order of CLIP, NOP and FCGET pairs.
    constexpr std::array<std::array<unsigned,2>,14> cases{{
        {0,6},{1,6},{2,6},{3,6},{3,4},{3,5},{4,5},
        {5,4},{0,0},{3,3},{8,4},{7,4},{4,8},{4,7}
    }};
    for (const auto& entry : cases)
    {
        s_fixture fixture{};
        fixture.state.timed.registers.vf[1] = inputs[entry[0]];
        fixture.state.timed.registers.vf[2] = inputs[entry[1]];
        if (!fixture.pair(clip(1,2)) || !fixture.pair() ||
            !fixture.pair() || !fixture.pair() || !fixture.pair(nop,fcget(1)))
        {
            return 1;
        }
        fixture.print(1,1);
    }
    s_fixture multi{};
    for (unsigned reg = 1; reg <= 4; ++reg)
    {
        multi.state.timed.registers.vf[reg] = inputs[reg-1u];
        if (!multi.pair(clip(reg,0),fcget(reg)))
        {
            return 2;
        }
    }
    for (unsigned reg = 5; reg <= 10; ++reg)
    {
        if (!multi.pair(nop,fcget(reg)))
        {
            return 3;
        }
    }
    multi.print(1,10);

    s_fixture alternating{};
    for (unsigned reg = 1; reg <= 4; ++reg)
    {
        alternating.state.timed.registers.vf[reg] = inputs[reg-1u];
    }
    alternating.state.timed.registers.vf[5] = inputs[6];
    if (!alternating.pair(clip(1,0)) || !alternating.pair(clip(1,5)) ||
        !alternating.pair(clip(2,0)) || !alternating.pair(clip(2,5)) ||
        !alternating.pair(clip(3,0)) || !alternating.pair(clip(3,5),fcget(1)) ||
        !alternating.pair(clip(4,0)) || !alternating.pair(clip(4,5),fcget(2)) ||
        !alternating.pair() || !alternating.pair(nop,fcget(3)) ||
        !alternating.pair() || !alternating.pair(nop,fcget(4)))
    {
        return 4;
    }
    alternating.print(1,4);
    return 0;
}
