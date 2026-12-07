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
    std::array<std::string,6> fields;
    std::size_t count = 0u;
    for (; std::cin >> fields[0];)
    {
        std::array<std::uint32_t,6> values{};
        if (++count > 65536u)
        {
            return 1;
        }
        for (std::size_t i = 0u; i < fields.size(); ++i)
        {
            if ((i != 0u && !(std::cin >> fields[i])) || !read_word(fields[i],values[i]))
            {
                return 1;
            }
        }
        const auto [word,a,b,acc,flags,latch] = values;
        const auto function = word & 63u;
        const auto fd = (word >> 6u) & 31u;
        const bool writes_acc = function == 30u || function == 31u;
        if ((function != 22u && (function < 28u || function > 31u)) ||
            (word & 0xfffff800u) != 0x46020800u ||
            (writes_acc ? fd != 0u : fd > 3u) || latch > 2u ||
            (latch == 2u && (acc & 0x7fffffffu) != 0x7fffffffu))
        {
            return 2;
        }
        ee::s_cop1_local_state state{};
        for (unsigned i = 0u; i < state.fpr.size(); ++i)
        {
            state.fpr[i] = 0xdead0000u+i;
        }
        state.fpr[1] = a;
        state.fpr[2] = b;
        state.acc = acc;
        state.fcr31 = flags;
        if (latch != 0u)
        {
            state.acc_overflow = latch == 2u;
        }
        const auto before = state;
        const auto result = ee::retire_cop1_candidate(state,word,true);
        if (result.status != ee::e_cop1_local_status::completed || result.gpr || result.branch)
        {
            return 3;
        }
        const auto bits = writes_acc ? state.acc : state.fpr[fd];
        auto expected = before;
        expected.fcr31 = state.fcr31;
        if (writes_acc)
        {
            expected.acc = bits;
            expected.acc_overflow = state.acc_overflow;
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
            << std::setw(8) << state.fcr31 << ' ' << std::setw(8) << state.acc << ' '
            << std::setw(8) << (state.acc_overflow ? (*state.acc_overflow ? 2u : 1u) : 0u) << '\n';
    }
    return std::cin.eof() && std::cout && count != 0u ? 0 : 5;
}
