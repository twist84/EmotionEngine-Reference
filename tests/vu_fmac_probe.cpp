#include <ee_reference/vu_micro_execution.hpp>
#include <ee_reference/vu_observed_fp.hpp>

#include <iomanip>
#include <iostream>

namespace ee = ee_reference;

int main()
{
    constexpr auto unit = ee::e_vu_unit::vu0;
    ee::s_vu_micro_state state{};
    std::array<ee::s_vu_vector,256> memory{};
    constexpr ee::s_vu_vector input{0xb063b75bu,0x8701ce82u,0x46fcc888u,0x793cc535u};
    constexpr std::array<std::uint32_t,9> literal{
        0x42fecccdu,0x42546666u,0x43d80d3eu,0xc7f079b3u,0x43a0da10u,
        0x43a02666u,0x43546e14u,0x42f23333u,0x3dd3dd98u};
    state.timed.registers.vf[1] = input;
    const auto pair = [&](unsigned upper,std::uint32_t data)
    {
        return ee::execute_vu_micro_pair(state,memory,unit,data,upper|0x80000000u).has_value();
    };
    if (!pair(0x2ffu,literal[0]))
    {
        return 1;
    }
    ee::s_vu_vector mul{},add{};
    for (unsigned lane = 0; lane < 4; ++lane)
    {
        const auto dest = (8u>>lane)<<21u;
        const auto mul_op = 0x1eu | dest | (2u<<6u) | (1u<<11u);
        const auto add_op = 0x22u | dest | (3u<<6u) | (2u<<11u);
        if (!pair(mul_op,literal[2u*lane+1u]) ||
            state.i != literal[2u*lane+1u] ||
            !pair(add_op,literal[2u*lane+2u]) ||
            state.i != literal[2u*lane+2u])
        {
            return 2;
        }
        mul[lane] = ee::vu_observed_fp::multiply(input[lane],literal[2u*lane]);
        add[lane] = ee::vu_observed_fp::add(mul[lane],literal[2u*lane+1u]);
    }
    if (!ee::advance_vu_micro_memory(state,memory,unit,4))
    {
        return 3;
    }
    const auto print = [](const ee::s_vu_vector& values)
    {
        for (const auto word : values)
        {
            std::cout << std::hex << std::setw(8) << std::setfill('0') << word << ' ';
        }
        std::cout << '\n';
    };
    // Separate model outputs; neither model is adjusted to transcript.
    print(state.timed.registers.read_vf(1));
    print(state.timed.registers.read_vf(2));
    print(state.timed.registers.read_vf(3));
    print(input);
    print(mul);
    print(add);
    return 0;
}
