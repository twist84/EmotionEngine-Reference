#include <ee_reference/vu_state.hpp>

#include <iomanip>
#include <iostream>

namespace ee=ee_reference;

int main()
{
    constexpr ee::s_vu_vector a{0x40000000u,0xc0400000u,0x40800000u,0x3f800000u};
    constexpr ee::s_vu_vector b{0xc0000000u,0x3f800000u,0x40000000u,0x3f800000u};
    constexpr ee::s_vu_vector prior{0x41000000u,0x41000000u,0x41000000u,0x41000000u};
    const auto word=[](std::uint32_t value)
    {
        std::cout << ' ' << std::hex << std::setw(8) << std::setfill('0') << value << std::dec;
    };
    for (unsigned mask=1u;mask<16u;++mask)
    {
        const auto result=ee::evaluate_vu_vector_candidate(ee::e_vu_vector_op::add,
            ee::e_vu_operand::vector,a,b,0u,{},prior,mask,5u,0u,0u);
        if (!result)
        {
            return 1;
        }
        std::cout << "add " << mask;
        for (auto lane : result->value)
        {
            word(lane);
        }
        word(result->mac);
        word(result->status);
        std::cout << '\n';
    }
    constexpr std::array<std::array<std::uint32_t,2>,4> operands{{
        {0x40800000u,0x40000000u},{0x3f800000u,0u},{0u,0u},{0xbf800000u,0u}}};
    for (std::size_t i=0u;i<operands.size();++i)
    {
        const auto result=ee::evaluate_vu_fdiv_candidate(ee::e_vu_fdiv_op::div,operands[i][0],operands[i][1]);
        if (!result || result->latency!=7u)
        {
            return 2;
        }
        std::cout << "div " << i;
        word(result->bits);
        word(ee::specified_vu_fdiv_flags(0u,result->invalid,result->zero_division));
        std::cout << '\n';
    }
    return 0;
}
