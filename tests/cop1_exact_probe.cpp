#include <ee_reference/cop1_execution.hpp>

#include <charconv>
#include <iomanip>
#include <iostream>
#include <string>

namespace ee = ee_reference;

bool read_word(const std::string& text,std::uint32_t& value)
{
    const auto parsed = std::from_chars(text.data(),text.data()+text.size(),value,16);
    return text.size() == 8u && parsed.ec == std::errc{} &&
        parsed.ptr == text.data()+text.size();
}

int main()
{
    std::string token,a_text,b_text,flags_text;
    std::size_t count = 0u;
    for (; std::cin >> token;)
    {
        std::uint32_t word{},a{},b{},flags{};
        if (++count > 65536u || !(std::cin >> a_text >> b_text >> flags_text) ||
            !read_word(token,word) || !read_word(a_text,a) ||
            !read_word(b_text,b) || !read_word(flags_text,flags))
        {
            return 1;
        }
        const auto function = word & 63u;
        const bool accumulate = function >= 24u && function <= 26u;
        const bool unary = function == 4u || function == 36u || function == 32u;
        const auto format = word >> 21u;
        const auto fs = (word >> 11u) & 31u;
        const auto ft = (word >> 16u) & 31u;
        const auto fd = (word >> 6u) & 31u;
        // Restrict this original test protocol to the reviewed encodings.
        if (!(function <= 4u || accumulate || function == 36u || function == 32u) ||
            format != (function == 32u ? 0x234u : 0x230u) ||
            (function == 4u ? (fs != 0u || ft != 2u) :
                (fs != 1u || ft != (unary ? 0u : 2u))) ||
            (accumulate ? fd != 0u : fd > 3u))
        {
            return 2;
        }
        ee::s_cop1_local_state state{};
        for (unsigned i = 0u; i < state.fpr.size(); ++i)
        {
            state.fpr[i] = 0xdead0000u + i;
        }
        state.fpr[1] = a;
        state.fpr[2] = function == 4u ? a : b;
        state.fcr31 = flags;
        state.acc = 0x12345678u;
        const auto before = state;
        const auto result = ee::retire_cop1_candidate(state,word,true);
        if (result.status != ee::e_cop1_local_status::completed || result.gpr || result.branch)
        {
            return 3;
        }
        const auto bits = accumulate ? state.acc : state.fpr[fd];
        auto expected = before;
        expected.fcr31 = state.fcr31;
        if (accumulate)
        {
            expected.acc = bits;
        }
        else
        {
            expected.fpr[fd] = bits;
        }
        if (state != expected)
        {
            return 4;
        }
        std::cout << std::hex << std::setfill('0') << std::setw(8) << bits << ' '
            << std::setw(8) << state.fcr31 << '\n';
    }
    return std::cin.eof() && std::cout && count != 0u ? 0 : 5;
}
