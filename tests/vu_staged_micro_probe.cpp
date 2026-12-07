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
    std::array<std::string,19> fields;
    std::size_t count = 0u;
    for (; std::cin >> fields[0];)
    {
        std::array<std::uint32_t,19> v{};
        if (++count > 65536u)
        {
            return 1;
        }
        for (std::size_t i = 0u; i < fields.size(); ++i)
        {
            if ((i != 0u && !(std::cin >> fields[i])) || !read_word(fields[i],v[i]))
            {
                return 1;
            }
        }
        const auto word = v[1];
        const bool fdiv = (word & 0x80000000u) != 0u;
        const auto selector = word & 0x7ffu;
        const auto op = word & 63u;
        const bool to_acc = !fdiv && (selector == 0x2bdu || selector == 0x2beu ||
            selector == 0x2fdu || selector == 0x2feu);
        const auto fs = (word >> 11u) & 31u;
        const auto ft = (word >> 16u) & 31u;
        const auto dest = fdiv || to_acc ? 3u : (word >> 6u) & 31u;
        if (v[0] > 1u || v[18] > 1u || fs > 3u || ft > 3u || dest > 3u ||
            (fdiv ? ((word & 0xfe000000u) != 0x80000000u ||
                selector < 0x3bcu || selector > 0x3beu) :
                ((word & 0xfe000000u) != 0u || (!to_acc && op != 0x29u &&
                    op != 0x2du && op != 0x2eu))) || (!fdiv && v[18] != 0u))
        {
            return 2;
        }
        const auto unit = v[0] ? ee::e_vu_unit::vu1 : ee::e_vu_unit::vu0;
        ee::s_vu_micro_state state{};
        auto& regs = state.timed.registers;
        auto& q = state.timed.clock.external.q;
        for (unsigned reg = 0u; reg < regs.vf.size(); ++reg)
        {
            for (unsigned lane = 0u; lane < 4u; ++lane)
            {
                regs.vf[reg][lane] = reg >= 1u && reg <= 3u ?
                    v[2u+(reg-1u)*4u+lane] : 0xdead0000u+reg*4u+lane;
            }
        }
        for (unsigned lane = 0u; lane < 4u; ++lane)
        {
            regs.acc[lane] = v[14u+lane];
        }
        regs.vi[1] = 0x9876u;
        regs.mac = 0x1234u;
        regs.clip = 0x654321u;
        regs.status = 0x789u;
        q.status = regs.status;
        q.q = 0x11223344u;
        const auto before = regs;
        std::array<ee::s_vu_vector,1024> backing{};
        const auto memory = std::span(backing).first(v[0] ? 1024u : 256u);
        const auto issued = ee::execute_vu_micro_pair(state,memory,unit,
            fdiv ? word : 0x8000033cu,fdiv ? 0x2ffu : word);
        if (!issued || issued->stall != 0u || state.cursor.pc != 8u ||
            regs.vf != before.vf || regs.mac != before.mac || regs.status != before.status ||
            ee::read_vu_physical_acc(state.timed) != before.acc || q.q != 0x11223344u)
        {
            return 3;
        }
        const auto forwarded = regs.acc;
        if (fdiv)
        {
            const unsigned latency = selector == 0x3beu ? 13u : 7u;
            if (!q.pending || q.remaining != latency-1u)
            {
                return 4;
            }
            if (v[18] != 0u)
            {
                const auto wait = ee::execute_vu_micro_pair(state,memory,unit,0x800003bfu,0x2ffu);
                if (!wait || wait->stall != latency-1u || state.cursor.pc != 16u)
                {
                    return 4;
                }
            }
            else if (!ee::advance_vu_micro_memory(state,memory,unit,latency-2u) ||
                q.q != 0x11223344u || regs.status != before.status || q.remaining != 1u ||
                !ee::advance_vu_micro_memory(state,memory,unit,1u))
            {
                return 4;
            }
            if (q.pending || q.remaining != 0u || regs.mac != before.mac)
            {
                return 4;
            }
        }
        else if (!ee::advance_vu_micro_memory(state,memory,unit,2u) ||
            regs.vf != before.vf || regs.mac != before.mac || regs.status != before.status ||
            ee::read_vu_physical_acc(state.timed) != before.acc ||
            !ee::advance_vu_micro_memory(state,memory,unit,1u))
        {
            return 5;
        }
        auto expected_vf = before.vf;
        if (!fdiv && !to_acc && dest != 0u)
        {
            expected_vf[dest] = regs.vf[dest];
        }
        if (regs.vf != expected_vf || regs.vi != before.vi || regs.clip != before.clip ||
            (!to_acc && regs.acc != before.acc) || forwarded != regs.acc ||
            ee::read_vu_physical_acc(state.timed) != regs.acc)
        {
            return 6;
        }
        for (const auto& item : backing)
        {
            if (item != ee::s_vu_vector{})
            {
                return 6;
            }
        }
        std::cout << std::hex << std::setfill('0');
        for (const auto value : regs.read_vf(dest))
        {
            std::cout << std::setw(8) << value << ' ';
        }
        for (const auto value : regs.acc)
        {
            std::cout << std::setw(8) << value << ' ';
        }
        std::cout << std::setw(8) << regs.mac << ' ' << std::setw(8) << regs.status << ' '
            << std::setw(8) << q.q << '\n';
    }
    return std::cin.eof() && std::cout && count != 0u ? 0 : 7;
}
