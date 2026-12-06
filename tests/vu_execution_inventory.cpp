#include <ee_reference/vu_micro_execution.hpp>

#include <iostream>

namespace ee = ee_reference;

int main()
{
    // One canonical nonzero-operand representative of every fixed
    // micro leaf, with independent expected VU1-only names. This is
    // an execution coverage check, not a result or timing oracle.
    constexpr std::array<std::string_view,17> vu1_only{
        "mfp","waitp","xgkick","xtop","esadd","ersadd","eleng","erleng",
        "eatanxy","eatanxz","esum","ercpr","esqrt","ersqrt","esin","eatan","eexp"};
    unsigned upper_count = 0, lower_count = 0, accepted = 0, rejected = 0;
    for (const auto& row : ee::specified_encodings)
    {
        const bool upper = row.domain == ee::e_domain::vu_upper;
        if (!upper && row.domain != ee::e_domain::vu_lower)
        {
            continue;
        }
        upper_count += static_cast<unsigned>(upper);
        lower_count += static_cast<unsigned>(!upper);
        constexpr unsigned operands = (8u << 21u) | (1u << 11u) |
            (2u << 16u) | (3u << 6u);
        const auto word = row.value | (operands & ~row.mask);
        const auto decoded = ee::decode(row.domain,word);
        if (!decoded.instruction || decoded.instruction->name != row.name)
        {
            std::cerr << "selector " << row.name << '\n';
            return 1;
        }
        bool only_vu1 = false;
        for (const auto name : vu1_only)
        {
            only_vu1 |= row.name == name;
        }
        for (const auto unit : {ee::e_vu_unit::vu0,ee::e_vu_unit::vu1})
        {
            ee::s_vu_micro_state state{};
            std::array<ee::s_vu_vector,1024> storage{};
            std::span<ee::s_vu_vector> memory{storage.data(),
                unit == ee::e_vu_unit::vu1 ? 1024u : 256u};
            state.timed.registers.vi[1] = 1u;
            state.timed.registers.vi[2] = 2u;
            state.timed.registers.vf[1] = {0x3f000000u,0x3f800000u,0x40000000u,0x40800000u};
            state.timed.registers.vf[2] = {0x3f800000u,0x40000000u,0x40400000u,0x40800000u};
            state.timed.registers.acc = state.timed.registers.vf[1];
            state.i = 0x3f000000u;
            state.r = 1u;
            state.timed.clock.external.q.q = 0x3f800000u;
            state.timed.clock.external.p.p = 0x3f800000u;
            memory[1] = {0x8001u,0x10000000u,0,0};
            ee::s_vu_external_inputs inputs{};
            inputs.top = 1u;
            inputs.itop = 2u;
            inputs.path1 = ee::s_vu_path1_inputs{1u,false};
            const bool expected = unit == ee::e_vu_unit::vu1 || !only_vu1;
            const auto result = ee::execute_vu_micro_pair(state,memory,unit,
                upper ? 0x8000033cu : word,upper ? word : 0x2ffu,false,inputs);
            if (result.has_value() != expected ||
                (result && (result->stall != 0u || state.cursor.pc != 8u)) ||
                (!result && state.cursor.pc != 0u))
            {
                std::cerr << "execution " << row.name << " word " << std::hex << word
                    << " unit " << (unit == ee::e_vu_unit::vu1 ? 1 : 0) << '\n';
                return 2;
            }
            if (result)
            {
                ++accepted;
                if (!ee::advance_vu_micro_memory(state,memory,unit,64u))
                {
                    return 3;
                }
            }
            else
            {
                ++rejected;
            }
        }
    }
    std::cout << "micro leaves " << upper_count << " upper, " << lower_count
        << " lower; accepted " << accepted << ", unit-rejected " << rejected << '\n';
    return upper_count == 95u && lower_count == 69u && accepted == 311u &&
        rejected == 17u ? 0 : 4;
}
