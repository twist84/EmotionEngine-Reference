#pragma once

#include <array>
#include <charconv>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <system_error>

namespace peer_vu_capture
{
using t_vector = std::array<std::uint32_t,4>;
using t_snapshot = std::array<t_vector,4>;

struct s_case
{
    std::uint32_t ordinal, upper;
    t_snapshot vf;
};

inline constexpr std::uint32_t lower_nop = 0x8000033cu, upper_nop = 0x2ffu;
inline constexpr unsigned pairs = 8u;

constexpr std::uint32_t upper_at(const s_case& item,unsigned index)
{
    return index == 0u ? item.upper : upper_nop | (index == pairs-2u ? 0x40000000u : 0u);
}

inline bool valid_upper(std::uint32_t upper)
{
    const auto selector = upper & 0x7ffu;
    const bool conversion = (selector >= 0x13cu && selector <= 0x13fu) ||
        (selector >= 0x17cu && selector <= 0x17fu);
    const auto op = upper & 63u;
    return (upper & 0xfe000000u) == 0u && ((upper >> 11u)&31u) <= 3u &&
        ((upper >> 16u)&31u) <= 3u && (conversion ||
        (((upper >> 6u)&31u) <= 3u &&
         (op <= 3u || op == 0x28u || op == 0x2au || op == 0x2cu)));
}

inline bool read_word(const std::string& text,std::uint32_t& value)
{
    const auto parsed = std::from_chars(text.data(),text.data()+text.size(),value,16);
    return text.size() == 8u && parsed.ec == std::errc{} &&
        parsed.ptr == text.data()+text.size();
}

template<class F>
int run(F execute)
{
    std::string token;
    std::uint32_t count = 0u;
    for (; std::cin >> token;)
    {
        s_case item{};
        if (count >= 8192u || !read_word(token,item.ordinal) || item.ordinal != count ||
            !(std::cin >> token) || !read_word(token,item.upper) || !valid_upper(item.upper))
        {
            return 1;
        }
        item.vf[0] = {0u,0u,0u,0x3f800000u};
        for (unsigned reg = 1u; reg < 4u; ++reg)
        {
            for (auto& lane : item.vf[reg])
            {
                if (!(std::cin >> token) || !read_word(token,lane))
                {
                    return 1;
                }
            }
        }
        t_snapshot result{};
        if (!execute(item,result))
        {
            std::cerr << "execution incomplete at ordinal " << count << '\n';
            return 2;
        }
        std::cout << std::hex << std::setfill('0') << std::setw(8) << count;
        for (const auto& reg : result)
        {
            for (const auto lane : reg)
            {
                std::cout << ' ' << std::setw(8) << lane;
            }
        }
        std::cout << '\n';
        ++count;
    }
    return std::cin.eof() && std::cout && count != 0u ? 0 : 3;
}
}
