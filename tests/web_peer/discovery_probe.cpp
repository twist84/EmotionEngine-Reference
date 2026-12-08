#include "analysis.hpp"

#include <cstdint>
#include <iostream>
#include <string_view>
#include <vector>

namespace
{
constexpr std::uint32_t base = 0x00100000u;

std::vector<std::uint8_t> encode(const std::vector<std::uint32_t>& words)
{
    std::vector<std::uint8_t> bytes;
    for (const auto word : words)
    {
        for (unsigned i=0u;i<4u;++i)
        {
            bytes.push_back(static_cast<std::uint8_t>(word>>(8u*i)));
        }
    }
    return bytes;
}

template<typename T>
void array(const T& values)
{
    bool first=true;
    std::cout << '[';
    for (const auto value : values)
    {
        if (!first)
        {
            std::cout << ',';
        }
        first=false;
        std::cout << value;
    }
    std::cout << ']';
}

void record(std::string_view name,const std::vector<std::uint32_t>& words,
    const std::vector<std::uint32_t>& strong,const std::vector<std::uint32_t>& weak,
    const recomp::Program& p,bool passed,bool split=false)
{
    std::vector<std::uint32_t> code;
    for (std::uint32_t pc=p.base;pc<p.end;pc+=4u)
    {
        if (p.is_code(pc))
        {
            code.push_back(pc);
        }
    }
    std::cout << "{\"case\":\"" << name << "\",\"base\":" << base
        << ",\"split\":" << (split?"true":"false") << ",\"words\":";
    array(words);
    std::cout << ",\"strong\":"; array(strong);
    std::cout << ",\"weak\":"; array(weak);
    std::cout << ",\"functions\":"; array(p.functions);
    std::cout << ",\"entries\":"; array(p.entries);
    std::cout << ",\"rejected\":"; array(p.rejected);
    std::cout << ",\"code\":"; array(code);
    std::cout << ",\"passed\":" << (passed?"true":"false") << "}\n";
}
}

int main()
{
    const std::vector<std::uint32_t> words{0x03e00008u,0u,1u,1u,
        0x24020001u,0x03e00008u,0u,1u,0x03e00008u,0u,1u,1u};
    auto changed=words;
    changed[4]=1u;
    const auto a=recomp::Image::raw(base,encode(words),{base,base+48u});
    const auto b=recomp::Image::raw(base,encode(changed),{base,base+48u});
    const std::vector<std::uint32_t> strong{base};
    const std::vector<std::uint32_t> weak{base+16u,base+28u};
    const auto initial=recomp::analyse(a,strong);
    const bool initial_ok=initial.functions.contains(base) && initial.is_code(base) &&
        !initial.entries.contains(base+16u) && !initial.is_code(base+16u);
    record("initial",words,strong,{},initial,initial_ok);
    const auto feedback=recomp::analyse(a,strong,{},weak);
    const bool feedback_ok=feedback.entries.contains(base+16u) &&
        !feedback.functions.contains(base+16u) && feedback.is_code(base+16u) &&
        feedback.rejected.contains(base+28u) && !feedback.is_code(base+28u);
    record("weak_feedback",words,strong,weak,feedback,feedback_ok);
    const auto other=recomp::analyse(b,strong,{},weak);
    const bool other_ok=other.rejected.contains(base+16u) &&
        !other.entries.contains(base+16u) && !other.is_code(base+16u);
    record("other_image_same_va",changed,strong,weak,other,other_ok);
    const std::vector<std::uint32_t> explicit_seeds{base,base+28u};
    const auto declared=recomp::analyse(a,explicit_seeds);
    const bool declared_ok=declared.functions.contains(base+28u) &&
        declared.entries.contains(base+28u) && !declared.is_code(base+28u);
    record("strong_invalid",words,explicit_seeds,{},declared,declared_ok);
    const auto split=recomp::Image::split(base,encode(words),16u,28u);
    const std::vector<std::uint32_t> split_seeds{base,base+16u,base+32u};
    const auto region=recomp::analyse(split,split_seeds);
    const bool split_ok=region.functions.contains(base+16u) &&
        region.is_code(base+16u) && !region.functions.contains(base) &&
        !region.functions.contains(base+32u);
    record("split_nonexecutable",words,split_seeds,{},region,split_ok,true);
    return initial_ok && feedback_ok && other_ok && declared_ok && split_ok?0:1;
}
