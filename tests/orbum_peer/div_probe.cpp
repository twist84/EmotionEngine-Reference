#include "resource_shim.hpp"

#include <bit>
#include <iomanip>
#include <iostream>
#include <string_view>

using t_state=std::array<udword,4>;
constexpr t_state before{0x1122334455667788ULL,0x99aabbccddeeff00ULL,
    0x123456789abcdef0ULL,0xfedcba9876543210ULL};

constexpr udword extend(uword word)
{
    return std::uint64_t{word}|((word&0x80000000u)!=0u?0xffffffff00000000ULL:0u);
}

std::array<udword,2> words(uword x,uword y,bool is_signed)
{
    if (y==0u)
    {
        return {extend(is_signed && (x&0x80000000u)!=0u?1u:0xffffffffu),extend(x)};
    }
    if (is_signed)
    {
        const auto a=static_cast<sdword>(std::bit_cast<sword>(x));
        const auto b=static_cast<sdword>(std::bit_cast<sword>(y));
        return {extend(static_cast<uword>(a/b)),extend(static_cast<uword>(a%b))};
    }
    return {extend(x/y),extend(x%y)};
}

void print(const t_state& state)
{
    std::cout << '[';
    for (std::size_t i=0u;i<state.size();++i)
    {
        if (i!=0u)
        {
            std::cout << ',';
        }
        std::cout << '"' << std::hex << std::setw(16) << std::setfill('0') << state[i] << '"';
    }
    std::cout << ']' << std::dec;
}

int main()
{
    constexpr std::array operands{0u,1u,2u,3u,0x7fffffffu,0x80000000u,
        0x80000001u,0xfffffffdu,0xffffffffu};
    constexpr std::array<std::string_view,4> names{"DIV","DIVU","DIV1","DIVU1"};
    constexpr std::array methods{&CEeCoreInterpreter::DIV,&CEeCoreInterpreter::DIVU,
        &CEeCoreInterpreter::DIV1,&CEeCoreInterpreter::DIVU1};
    std::size_t checks=0u,differences=0u,zero_differences=0u,bank_differences=0u;
    bool passed=true;
    for (std::size_t op=0u;op<methods.size();++op)
    {
        for (const auto x:operands)
        {
            for (const auto y:operands)
            {
                s_core core;
                auto& bank=core.resources.ee.core.r5900;
                bank.gpr[1].words={0xaaaaaaaa00000000ULL|x,0x0123456789abcdefULL};
                bank.gpr[2].words={0xbbbbbbbb00000000ULL|y,0xfedcba9876543210ULL};
                bank.lo.words={before[0],before[1]};
                bank.hi.words={before[2],before[3]};
                const auto gpr_before=bank.gpr;
                CEeCoreInterpreter interpreter{&core};
                (interpreter.*methods[op])({});
                const t_state observed{bank.lo.words[0],bank.lo.words[1],
                    bank.hi.words[0],bank.hi.words[1]};
                const auto result=words(x,y,(op%2u)==0u);
                auto expected=before;
                if (y!=0u)
                {
                    expected[0]=result[0];
                    expected[2]=result[1];
                }
                auto selected=before;
                selected[op/2u]=result[0];
                selected[2u+op/2u]=result[1];
                bool gpr_preserved=true;
                for (std::size_t reg=0u;reg<bank.gpr.size();++reg)
                {
                    gpr_preserved=gpr_preserved&&bank.gpr[reg].words==gpr_before[reg].words;
                }
                const bool ok=observed==expected&&gpr_preserved;
                const bool difference=observed!=selected;
                passed=passed&&ok;
                ++checks;
                differences+=difference?1u:0u;
                zero_differences+=difference&&y==0u?1u:0u;
                bank_differences+=difference&&y!=0u&&op>=2u?1u:0u;
                std::cout << "{\"op\":\"" << names[op] << "\",\"x\":" << x
                    << ",\"y\":" << y << ",\"before\":";
                print(before);std::cout << ",\"expected_source_policy\":";print(expected);
                std::cout << ",\"observed\":";print(observed);
                std::cout << ",\"selected_bank_policy\":";print(selected);
                std::cout << ",\"gpr_preserved\":" << (gpr_preserved?"true":"false")
                    << ",\"policy_difference\":" << (difference?"true":"false")
                    << ",\"passed\":" << (ok?"true":"false") << "}\n";
            }
        }
    }
    std::cout << "{\"case\":\"summary\",\"checks\":" << checks
        << ",\"policy_differences\":" << differences << ",\"zero_differences\":" << zero_differences
        << ",\"bank_differences_nonzero\":" << bank_differences
        << ",\"passed\":" << (passed?"true":"false") << "}\n";
    return passed?0:1;
}
