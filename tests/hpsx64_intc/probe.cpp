#include <ee_reference/irq_observations.hpp>

#include <array>
#include <cstdint>
#include <iostream>

struct s_expression
{
    unsigned line, kind;
    bool shifted;
    std::uint32_t (*execute)(std::uint32_t,std::uint32_t);
};

#include "intc_expressions.inc"

namespace d = ee_reference::devices;

int main()
{
    constexpr std::array<std::uint32_t,10> initial{0u,1u,0x7fffu,0x8000u,
        0xffffu,0x10000u,0x80000000u,0xffffffffu,0xaaaaaaaau,0x55555555u};
    unsigned cases=0u,failed=0u;
    for (const auto& expression:expressions)
    {
        for (const auto state:initial)
        {
            // For an unshifted input, exercise every single bit plus
            // zero and broad masks. For an upstream signed literal 1
            // shift, avoid the sign-bit case and undefined oversized shifts.
            const unsigned count=expression.shifted?31u:36u;
            for (unsigned i=0u;i<count;++i)
            {
                const auto input=expression.shifted?i:i<32u?std::uint32_t{1}<<i:
                    i==32u?0u:i==33u?0xffffffffu:i==34u?0xaaaaaaaau:0x55555555u;
                const auto mask=expression.shifted?std::uint32_t{1}<<input:input;
                std::uint32_t expected=0u;
                if (expression.kind==0u)
                {
                    expected=d::observe_intc_status_write({state,0u},mask).status;
                }
                else if (expression.kind==1u)
                {
                    expected=d::observe_intc_mask_write({0u,state},mask).mask;
                }
                else
                {
                    expected=state|mask;
                }
                const auto actual=expression.execute(state,input);
                const bool match=actual==expected;
                ++cases;
                if (!match)
                {
                    ++failed;
                }
                std::cout<<"{\"line\":"<<expression.line<<",\"kind\":"<<expression.kind
                    <<",\"shifted\":"<<expression.shifted<<",\"initial\":"<<state
                    <<",\"input\":"<<input<<",\"mask\":"<<mask<<",\"actual\":"<<actual
                    <<",\"expected\":"<<expected<<",\"match\":"<<match<<"}\n";
            }
        }
    }
    std::cout<<"{\"cases\":"<<cases<<",\"failed\":"<<failed<<"}\n";
    return failed==0u?0:1;
}
