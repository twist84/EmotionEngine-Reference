#include <ee_reference/vu_micro_execution.hpp>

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
    std::array<std::string,14> fields;
    std::size_t count = 0u;
    for (; std::cin >> fields[0];)
    {
        std::array<std::uint32_t,14> values{};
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
        const auto upper = values[1];
        const auto selector = upper & 0x7ffu;
        const bool fixed = (selector >= 0x13cu && selector <= 0x13fu) ||
            (selector >= 0x17cu && selector <= 0x17fu);
        const auto op = upper & 63u;
        const auto fs = (upper >> 11u) & 31u;
        const auto ft = (upper >> 16u) & 31u;
        const auto dest = fixed ? ft : (upper >> 6u) & 31u;
        if (values[0] > 1u || (upper & 0xfe000000u) != 0u ||
            fs > 3u || ft > 3u || dest > 3u ||
            (!fixed && op > 3u && op != 0x28u && op != 0x2au && op != 0x2cu))
        {
            return 2;
        }
        const auto unit = values[0] ? ee::e_vu_unit::vu1 : ee::e_vu_unit::vu0;
        ee::s_vu_micro_state state{};
        auto& regs = state.timed.registers;
        regs.vf[0] = {0xdead0000u,0xdead0001u,0xdead0002u,0xdead0003u};
        for (unsigned reg = 1u; reg < regs.vf.size(); ++reg)
        {
            for (unsigned lane = 0u; lane < 4u; ++lane)
            {
                regs.vf[reg][lane] = reg <= 3u ? values[2u+(reg-1u)*4u+lane] :
                    0xabcd0000u + reg*4u + lane;
            }
        }
        regs.vi[1] = 0x9876u;
        regs.acc = {1u,2u,3u,4u};
        regs.mac = 0x1234u;
        regs.clip = 0x654321u;
        regs.status = 0x789u;
        state.timed.clock.external.q.status = regs.status;
        state.i = 0x13572468u;
        state.r = 0x123456u;
        std::array<ee::s_vu_vector,1024> backing{};
        backing.front() = {5u,6u,7u,8u};
        const auto memory = std::span(backing).first(values[0] ? 1024u : 256u);
        const auto before = regs;
        const auto issued = ee::execute_vu_micro_pair(state,memory,unit,0x8000033cu,upper);
        if (!issued || issued->stall != 0u || state.cursor.pc != 8u ||
            regs.vf != before.vf || regs.mac != before.mac || regs.status != before.status ||
            !ee::advance_vu_micro_memory(state,memory,unit,2u) ||
            regs.vf != before.vf || regs.mac != before.mac || regs.status != before.status ||
            !ee::advance_vu_micro_memory(state,memory,unit,1u))
        {
            return 3;
        }
        auto expected_vf = before.vf;
        if (dest != 0u)
        {
            expected_vf[dest] = regs.vf[dest];
        }
        if (regs.vf != expected_vf || regs.vi != before.vi || regs.acc != before.acc ||
            regs.clip != before.clip || state.i != 0x13572468u || state.r != 0x123456u ||
            backing.front() != ee::s_vu_vector{5u,6u,7u,8u})
        {
            return 4;
        }
        for (std::size_t i = 1u; i < backing.size(); ++i)
        {
            if (backing[i] != ee::s_vu_vector{})
            {
                return 4;
            }
        }
        std::cout << std::hex << std::setfill('0');
        for (const auto word : regs.read_vf(dest))
        {
            std::cout << std::setw(8) << word << ' ';
        }
        std::cout << std::setw(8) << regs.mac << ' ' << std::setw(8) << regs.status << ' '
            << std::setw(8) << regs.clip << '\n';
    }
    return std::cin.eof() && std::cout && count != 0u ? 0 : 5;
}
