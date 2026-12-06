#include <ee_reference/vu_micro_execution.hpp>

#include <iomanip>
#include <iostream>

namespace ee = ee_reference;

namespace
{
// Reconstruct the operation sequences from pinned ps2autotests
// tests/vu/lower/fdivdelay.cpp. Initialize the already-prepared exact
// VF/Q values directly; the preparation's literal/flag effects are
// outside this register-output comparison.
constexpr std::array<std::string_view, 3> operations{"DIV", "SQRT", "RSQRT"};
constexpr std::array<std::string_view, 9> scenarios{
    "single waitq", "multiple waitq", "single delayed",
    "multiple delayed (1)", "multiple delayed (2)", "stalled (0)",
    "stalled (1)", "stalled (2)", "stalled with branch"};

struct s_case
{
    ee::s_vu_micro_state state{};
    std::array<ee::s_vu_vector, 256> memory{};

    bool pair(unsigned lower = 0x8000033cu, unsigned upper = 0x2ffu)
    {
        return ee::execute_vu_micro_pair(state, memory, ee::e_vu_unit::vu0,
            lower, upper).has_value();
    }

    bool fdiv(unsigned op, unsigned reg, unsigned upper = 0x2ffu)
    {
        const unsigned lower = 0x800003bcu + op;
        return pair(lower | (reg << 16u) | (3u << 23u) |
            (op == 1 ? 0u : 3u << 21u), upper);
    }

    static constexpr unsigned mulq(unsigned dest)
    {
        return 0x1cu | (15u << 21u) | (dest << 6u);
    }

    bool sample(unsigned first, unsigned last)
    {
        for (unsigned reg = first; reg <= last; ++reg)
        {
            if (!pair(0x8000033cu, mulq(reg)))
            {
                return false;
            }
        }
        return true;
    }

    bool run(unsigned op, unsigned scenario)
    {
        state.timed.clock.external.q.q = 0x3f800000u;
        state.timed.registers.vf[16][3] = 0x40800000u;
        state.timed.registers.vf[17][3] = 0x41800000u;
        constexpr unsigned waitq = 0x800003bfu;
        constexpr unsigned madd = 0x29u | (15u << 21u) | (30u << 6u) | (23u << 11u);
        constexpr unsigned clip = 0x1ffu | (14u << 21u) | (30u << 11u) | (30u << 16u);
        switch (scenario)
        {
        case 0:
            return fdiv(op,16,mulq(1)) && pair(waitq,mulq(2)) && sample(3,3);
        case 1:
            return fdiv(op,16,mulq(1)) && pair(waitq,mulq(2)) && sample(3,3) &&
                fdiv(op,17,mulq(4)) && pair(waitq,mulq(5)) && sample(6,6);
        case 2:
            return fdiv(op,16) && sample(1,14);
        case 3:
            return fdiv(op,16) && fdiv(op,17) && sample(1,14);
        case 4:
            return fdiv(op,16) && sample(1,1) && fdiv(op,17) && sample(2,14);
        case 5: case 6: case 7:
            if (!fdiv(op,16) || !pair(0x8000033cu,madd))
            {
                return false;
            }
            for (unsigned i = 0; i < scenario - 5u; ++i)
            {
                if (!pair(0x8000033cu,mulq(0)))
                {
                    return false;
                }
            }
            return pair(0x8000033cu,clip) && sample(1,14);
        case 8:
            // IBLTZ VI0 with a backward target: not taken. The CLIP
            // delay pair still executes and can stall on MADD VF30.
            return fdiv(op,16) && pair(0x580007feu,madd) &&
                pair(0x8000033cu,clip) && sample(1,14);
        default:
            return false;
        }
    }
};
}

int main()
{
    for (unsigned op = 0; op < operations.size(); ++op)
    {
        for (unsigned scenario = 0; scenario < scenarios.size(); ++scenario)
        {
            s_case fixture{};
            if (!fixture.run(op,scenario))
            {
                std::cerr << "rejected " << operations[op] << ' ' << scenarios[scenario] << '\n';
                return 1;
            }
            ee::advance_vu_timed(fixture.state.timed, 16);
            const unsigned count = scenario == 0 ? 3u : scenario == 1 ? 6u : 14u;
            for (unsigned reg = 1; reg <= count; ++reg)
            {
                std::cout << op << ' ' << scenario << ' ' << reg;
                for (auto word : fixture.state.timed.registers.read_vf(reg))
                {
                    std::cout << ' ' << std::hex << std::setw(8) << std::setfill('0') << word << std::dec;
                }
                std::cout << '\n';
            }
        }
    }
    return 0;
}
