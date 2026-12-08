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
    // Cross-check the exact source condition on every ordered
    // combination of initial states and raw single-bit/broad masks.
    unsigned pending_cases=0u,sequence_steps=0u;
    for (const auto status:initial)
    {
        for (unsigned i=0u;i<36u;++i)
        {
            const auto mask=i<32u?std::uint32_t{1}<<i:i==32u?0u:
                i==33u?0xffffffffu:i==34u?0xaaaaaaaau:0x55555555u;
            const auto actual=expression_pending(status,mask);
            const bool expected=d::observed_intc_pending({status,mask})!=0u;
            ++pending_cases;
            if (actual!=expected)
            {
                ++failed;
            }
            std::cout<<"{\"pending\":1,\"status\":"<<status<<",\"mask\":"<<mask
                <<",\"actual\":"<<actual<<",\"expected\":"<<expected<<"}\n";
        }
    }
    // Caller orders the exact isolated leaf statements. This is not
    // whole-handler execution; no bus write or interrupt callback runs.
    constexpr std::array<std::uint32_t,6> operands{0u,1u,0x80000000u,
        0xffffffffu,0xaaaaaaaau,0x55555555u};
    unsigned sequence=0u;
    for (const auto status:initial)
    {
        for (const auto mask:initial)
        {
            for (unsigned offset=0u;offset<operands.size();++offset)
            {
                d::s_intc_latches peer{status,mask},reference{status,mask};
                unsigned step=0u;
                for (const auto& expression:expressions)
                {
                    const auto input=operands[(offset+step)%operands.size()];
                    const auto before=peer;
                    if (expression.shifted)
                    {
                        return 2; // the exact pinned five operands are masks
                    }
                    if (expression.kind==0u)
                    {
                        peer.status=expression.execute(peer.status,input);
                        reference=d::observe_intc_status_write(reference,input);
                    }
                    else if (expression.kind==1u)
                    {
                        peer.mask=expression.execute(peer.mask,input);
                        reference=d::observe_intc_mask_write(reference,input);
                    }
                    else
                    {
                        peer.status=expression.execute(peer.status,input);
                        reference.status|=input;
                    }
                    const auto pending=expression_pending(peer.status,peer.mask);
                    const bool match=peer.status==reference.status && peer.mask==reference.mask &&
                        pending==(d::observed_intc_pending(reference)!=0u);
                    ++sequence_steps;
                    if (!match)
                    {
                        ++failed;
                    }
                    std::cout<<"{\"sequence\":"<<sequence<<",\"step\":"<<step
                        <<",\"line\":"<<expression.line<<",\"kind\":"<<expression.kind
                        <<",\"input\":"<<input<<",\"before_status\":"<<before.status
                        <<",\"before_mask\":"<<before.mask<<",\"status\":"<<peer.status
                        <<",\"mask\":"<<peer.mask<<",\"pending\":"<<pending
                        <<",\"match\":"<<match<<"}\n";
                    ++step;
                }
                ++sequence;
            }
        }
    }
    std::cout<<"{\"cases\":"<<cases<<",\"pending_cases\":"<<pending_cases
        <<",\"sequence_steps\":"<<sequence_steps<<",\"sequences\":"<<sequence
        <<",\"failed\":"<<failed<<"}\n";
    return failed==0u?0:1;
}
