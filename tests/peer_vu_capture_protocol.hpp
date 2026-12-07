#pragma once

#include <array>
#include <charconv>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <string_view>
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
inline constexpr unsigned pairs = 8u, flag_pairs = 10u, clip_pairs = 11u;
enum class e_mode { vf, flags, clip };

struct s_result
{
    t_snapshot vf{};
    std::array<std::uint32_t,5> flags{};
};

constexpr unsigned pair_count(e_mode mode)
{
    return mode == e_mode::clip ? clip_pairs : mode == e_mode::flags ? flag_pairs : pairs;
}

constexpr std::uint32_t lower_at(const s_case& item,unsigned index,e_mode mode)
{
    if (mode == e_mode::clip)
    {
        if (index >= 4u && index <= 7u)
        {
            return 0x38000000u | (index << 16u); // FCGET VI4..7
        }
        if (index == 8u)
        {
            return 0x20000000u | item.upper; // FCEQ VI1, candidate24
        }
    }
    else if (mode == e_mode::flags)
    {
        switch (index)
        {
        case 5u: return 0x34052000u; // FMAND VI5, VI4
        case 6u: return 0x2c2607ffu; // FSAND VI6, 0xfff
        case 7u: return 0x38070000u; // FCGET VI7
        default: break;
        }
    }
    return lower_nop;
}

inline bool capture_mode(int argc,char** argv,e_mode& mode)
{
    if (argc == 1)
    {
        mode = e_mode::vf;
        return true;
    }
    if (argc != 2)
    {
        return false;
    }
    const std::string_view arg(argv[1]);
    if (arg == "--flags")
    {
        mode = e_mode::flags;
        return true;
    }
    if (arg == "--clip")
    {
        mode = e_mode::clip;
        return true;
    }
    return false;
}

constexpr std::uint32_t upper_at(const s_case& item,unsigned index,e_mode mode)
{
    if (mode == e_mode::clip && index < 4u)
    {
        constexpr std::array<unsigned,4> regs{1u,2u,3u,1u};
        return 0x01c001ffu | (regs[index] << 11u); // CLIP VF, VF0.w
    }
    return mode != e_mode::clip && index == 0u ? item.upper :
        upper_nop | (index == pair_count(mode)-2u ? 0x40000000u : 0u);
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
int run(F execute,e_mode mode)
{
    std::string token;
    std::uint32_t count = 0u;
    for (; std::cin >> token;)
    {
        s_case item{};
        if (count >= 8192u || !read_word(token,item.ordinal) || item.ordinal != count ||
            !(std::cin >> token) || !read_word(token,item.upper) ||
            (mode == e_mode::clip ? item.upper > 0xffffffu : !valid_upper(item.upper)))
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
        s_result result{};
        if (!execute(item,result))
        {
            std::cerr << "execution incomplete at ordinal " << count << '\n';
            return 2;
        }
        std::cout << std::hex << std::setfill('0') << std::setw(8) << count;
        for (const auto& reg : result.vf)
        {
            for (const auto lane : reg)
            {
                std::cout << ' ' << std::setw(8) << lane;
            }
        }
        const unsigned flag_count = mode == e_mode::clip ? 5u : mode == e_mode::flags ? 3u : 0u;
        for (unsigned i = 0u; i < flag_count; ++i)
        {
            std::cout << ' ' << std::setw(8) << result.flags[i];
        }
        std::cout << '\n';
        ++count;
    }
    return std::cin.eof() && std::cout && count != 0u ? 0 : 3;
}
}
