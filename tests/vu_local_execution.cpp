#include <ee_reference/vu_local_execution.hpp>

namespace ee = ee_reference;

int main()
{
    using op = ee::e_vu_memory_op;
    ee::s_vu_register_file regs{};
    std::array<ee::s_vu_vector, 256> memory{};
    constexpr ee::s_vu_vector words{0x12345678u, 0x89abcdefu, 0xffff0001u, 0x80000000u};
    constexpr ee::s_vu_vector previous{1, 2, 3, 4};
    memory[3] = words;
    for (unsigned mask = 0; mask < 16; ++mask)
    {
        regs.vi[1] = 4;
        regs.vf[2] = previous;
        const auto load = ee::execute_vu_local_memory(regs, memory, false, op::lqd, 1, 2, mask);
        if (!load || load->qword != 3 || load->byte_offset != 48 || load->latency != 4 ||
            regs.vi[1] != 3 || regs.vf[2] != ee::specified_vu_vector_write(previous, words, mask, 2))
        {
            return 1;
        }
        regs.vf[2] = previous;
        const auto conflict = ee::execute_vu_local_memory(regs, memory, false, op::lqi, 1, 2, mask, 0, 2);
        if (!conflict || !conflict->vf_discarded || regs.vi[1] != 4 || regs.vf[2] != previous)
        {
            return 2;
        }
        regs.vi[2] = 0xabcd;
        memory[4] = previous;
        const auto store = ee::execute_vu_local_memory(regs, memory, false, op::isw, 1, 2, mask);
        if (!store || memory[4] != ee::specified_vu_vector_write(previous,
            {0xabcdu, 0xabcdu, 0xabcdu, 0xabcdu}, mask, 1))
        {
            return 3;
        }
        const auto integer = ee::execute_vu_local_memory(regs, memory, false, op::ilw, 1, 3, mask, -1);
        if (integer.has_value() != (std::popcount(mask) == 1))
        {
            return 4;
        }
        if (integer)
        {
            for (unsigned lane = 0; lane < 4; ++lane)
            {
                if ((mask & (8u >> lane)) != 0 && regs.vi[3] != (words[lane] & 0xffffu))
                {
                    return 5;
                }
            }
        }
    }
    regs.vi[1] = 3;
    regs.vf[2] = words;
    const auto sq = ee::execute_vu_local_memory(regs, memory, false, op::sqi, 1, 2, 15);
    if (!sq || regs.vi[1] != 4 || memory[3] != words)
    {
        return 6;
    }
    const auto sqd = ee::execute_vu_local_memory(regs, memory, false, op::sqd, 1, 0, 15);
    if (!sqd || regs.vi[1] != 3 || memory[3] != ee::specified_vf0)
    {
        return 7;
    }
    regs.vi[0] = 99;
    const auto zero = ee::execute_vu_local_memory(regs, memory, false, op::lqd, 0, 0, 15);
    if (!zero || zero->qword != 0 || !zero->vf_discarded || regs.read_vi(0) != 0)
    {
        return 8;
    }
    regs.vi[1] = 256;
    const auto outside = ee::execute_vu_local_memory(regs, memory, false, op::sqi, 1, 2, 15);
    if (outside || regs.vi[1] != 256 ||
        ee::execute_vu_local_memory(regs, memory, false, op::lq, 1, 2, 15, -1, {}, true) ||
        ee::execute_vu_local_memory(regs, memory, true, op::lq, 1, 2, 15))
    {
        return 9;
    }
    using branch = ee::e_vu_branch_op;
    // Historical VU0 JALR source/return register alias fixture.
    for (unsigned link : {1u, 2u})
    {
        regs.vi[1] = 6;
        const auto jump = ee::execute_vu_local_branch(regs, false, branch::jalr, 16, 1, link);
        if (!jump || jump->next_pc != 48 || jump->delay_pc != 24 || jump->link != 4 ||
            regs.vi[link] != 4)
        {
            return 10;
        }
    }
    for (unsigned bits = 0; bits <= 65535u; ++bits)
    {
        regs.vi[1] = static_cast<std::uint16_t>(bits);
        const bool negative = bits >= 32768;
        for (const auto kind : {branch::ibgez, branch::ibgtz, branch::iblez, branch::ibltz})
        {
            const bool take = kind == branch::ibgez ? !negative :
                kind == branch::ibgtz ? !negative && bits != 0 :
                kind == branch::iblez ? negative || bits == 0 : negative;
            const auto result = ee::execute_vu_local_branch(regs, false, kind, 32, 1, 0, -3);
            if (!result || result->taken != take || result->delay_pc != 40 ||
                result->next_pc != (take ? 16u : 48u))
            {
                return 11;
            }
        }
    }
    const auto bal = ee::execute_vu_local_branch(regs, false, branch::bal, 16, 0, 2, 3);
    if (!bal || bal->next_pc != 48 || regs.vi[2] != 4 ||
        ee::execute_vu_local_branch(regs, false, branch::b, 16, 0, 0, -100) ||
        ee::execute_vu_local_branch(regs, false, branch::b, 16, 0, 0, 0, true))
    {
        return 12;
    }
    return 0;
}
