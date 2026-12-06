#include <ee_reference/vu_cop2_transfer.hpp>

namespace ee = ee_reference;

int main()
{
    using o = ee::e_vu_cop2_outcome;
    constexpr auto unit = ee::e_vu_unit::vu0;
    ee::s_vu_micro_state state{};
    std::array<ee::s_vu_vector,256> memory{};
    ee::s_vu_cop2_context context{};
    constexpr ee::s_vu_vector gpr{0xdeadbeefu,0x12345678u,0x11223344u,0x55667788u};
    constexpr auto encode = [](unsigned selector,unsigned rt,unsigned reg,bool interlocked = false)
    {
        return 0x48000000u | (selector<<21u) | (rt<<16u) | (reg<<11u) |
            static_cast<unsigned>(interlocked);
    };
    const auto transfer = [&](unsigned selector,unsigned rt,unsigned reg,bool interlocked = false)
    {
        return ee::execute_vu_cop2_transfer(state,unit,encode(selector,rt,reg,interlocked),gpr,context);
    };
    state.timed.registers.vi[1] = 0x8001u;
    if (!ee::execute_vu_micro_pair(state,memory,unit,0x80000032u|(1u<<16u)|(5u<<6u),0x2ffu))
    {
        return 1;
    }
    context.micro_active = true;
    if (transfer(2,2,1).gpr != ee::s_vu_vector{0x8001u,0,gpr[2],gpr[3]} ||
        transfer(2,2,1,true).outcome != o::wait_completion ||
        transfer(6,2,1).outcome != o::conflicting_write ||
        transfer(6,2,2,true).outcome != o::wait_m_release)
    {
        return 2;
    }
    context.m_release = true;
    if (transfer(6,2,2,true).outcome != o::completed ||
        state.timed.registers.read_vi(2) != 0xbeefu)
    {
        return 3;
    }
    context.micro_active = false;
    if (transfer(2,2,1,true).outcome != o::wait_retirement ||
        !ee::advance_vu_micro_memory(state,memory,unit,3) ||
        transfer(2,2,1,true).gpr != ee::s_vu_vector{5,0,gpr[2],gpr[3]})
    {
        return 4;
    }
    context.macro_remaining[2] = 3;
    if (transfer(1,2,2).outcome != o::wait_macro ||
        transfer(6,2,2,true).remaining != 3 || transfer(2,2,0).outcome != o::completed)
    {
        return 5;
    }
    context.macro_remaining[2] = 0;
    if (transfer(5,2,2).outcome != o::completed || transfer(1,2,2).gpr != gpr ||
        transfer(5,2,0).outcome != o::completed ||
        transfer(1,2,0).gpr != ee::specified_vf0 ||
        transfer(5,0,2).outcome != o::completed ||
        transfer(1,2,2).gpr != ee::s_vu_vector{} ||
        transfer(1,0,2).gpr)
    {
        return 6;
    }
    state.timed.clock.external.q.status = 0x15u;
    if (transfer(6,2,16).outcome != o::completed ||
        state.timed.clock.external.q.status != ee::specified_vu_status_write(0x15u,gpr[0]) ||
        transfer(6,2,17).outcome != o::unsupported ||
        transfer(6,2,21).outcome != o::completed ||
        transfer(2,2,21).gpr != ee::s_vu_vector{gpr[0],0xffffffffu,gpr[2],gpr[3]} ||
        transfer(6,2,20).outcome != o::completed ||
        transfer(2,2,20).gpr != ee::s_vu_vector{gpr[0]&0x7fffffu,0,gpr[2],gpr[3]} ||
        transfer(2,2,26).outcome != o::unsupported)
    {
        return 7;
    }
    context.tpc = 0x12345u;
    const auto reset = transfer(6,2,28);
    if (transfer(2,2,26).gpr != ee::s_vu_vector{0x2345u,0,gpr[2],gpr[3]} ||
        transfer(6,2,27).cmsar0 != 0xbeefu ||
        !reset.fbrst || reset.fbrst->enable_readback != (gpr[0]&0xc0cu) ||
        transfer(6,2,31).outcome != o::unsupported)
    {
        return 8;
    }
    context.vu1_running = true;
    if (transfer(6,2,31).outcome != o::completed || transfer(6,2,31).launch_vu1_byte ||
        transfer(2,2,31).outcome != o::unsupported)
    {
        return 9;
    }
    context.vu1_running = false;
    const auto launch = ee::execute_vu_cop2_transfer(state,unit,encode(6,2,31),{0x100u,0,0,0},context);
    if (launch.launch_vu1_byte != 0x100u)
    {
        return 10;
    }
    context.micro_active = true;
    if (transfer(2,2,16).outcome != o::unsupported ||
        transfer(2,2,21).outcome != o::unsupported)
    {
        return 11;
    }
    context.flag_timing_safe = true;
    if (transfer(2,2,16).outcome != o::completed)
    {
        return 12;
    }
    if (ee::decode_vu_cop2_transfer(encode(2,2,1)|2u) ||
        ee::decode_vu_cop2_transfer(encode(3,2,1)) ||
        ee::execute_vu_cop2_transfer(state,ee::e_vu_unit::vu1,encode(2,2,1),gpr).outcome != o::unsupported)
    {
        return 13;
    }
    // Direct manual timing examples, no invented cache/bus durations.
    using op = ee::e_vu_cop2_transfer;
    using successor = ee::e_vu_macro_successor;
    if (ee::vu_cop2_successor_stall(op::qmtc2,2,successor::arithmetic) != 1u ||
        ee::vu_cop2_successor_stall(op::qmtc2,2,successor::transfer_from,2,true) != 2u ||
        ee::vu_cop2_successor_stall(op::qmtc2,2,successor::transfer_from,3,true) != 0u ||
        ee::vu_cop2_successor_stall(op::qmfc2,2,successor::transfer_to,2,true) != 0u ||
        ee::vu_cop2_successor_stall(op::qmtc2,2,successor::transfer_from,2,false) ||
        ee::vu_cop2_successor_stall(op::ctc2,2,successor::arithmetic,0,false,false))
    {
        return 14;
    }
    // Known coincident S-stage transfer takes whole-register priority
    // over upper/lower writes, but unrelated effects remain intact.
    state = {};
    context = {};
    state.timed.registers.vi[1] = 0x1234;
    state.timed.registers.vf[2] = {0xbf800000u,0,0,0};
    const unsigned abs = 0x1fdu | (8u<<21u) | (3u<<16u) | (2u<<11u);
    if (!ee::execute_vu_micro_pair(state,memory,unit,
        0x80000032u|(1u<<16u)|(5u<<6u),abs) ||
        !ee::advance_vu_micro_memory(state,memory,unit,2))
    {
        return 15;
    }
    context.micro_active = true;
    if (transfer(5,2,3).outcome != o::conflicting_write ||
        transfer(6,2,1).outcome != o::conflicting_write)
    {
        return 16;
    }
    context.same_s_write = true;
    if (transfer(5,2,3).outcome != o::completed ||
        transfer(6,2,1).outcome != o::completed ||
        !ee::advance_vu_micro_memory(state,memory,unit,1) ||
        state.timed.registers.read_vf(3) != gpr ||
        ee::read_vu_physical_vi(state.timed,1) != 0xbeefu)
    {
        return 17;
    }
    // Independently reviewed type-11 diagrams, pp.234–235,237–238:
    // exhaust all register fields, I bit, and every fixed-bit mutation.
    constexpr std::array<unsigned,4> selectors{1,2,5,6};
    constexpr std::array<ee::e_vu_cop2_transfer,4> operations{
        ee::e_vu_cop2_transfer::qmfc2,ee::e_vu_cop2_transfer::cfc2,
        ee::e_vu_cop2_transfer::qmtc2,ee::e_vu_cop2_transfer::ctc2};
    for (unsigned index = 0; index < selectors.size(); ++index)
    {
        for (unsigned rt = 0; rt < 32; ++rt)
        {
            for (unsigned reg = 0; reg < 32; ++reg)
            {
                for (bool interlocked : {false,true})
                {
                    const auto raw = encode(selectors[index],rt,reg,interlocked);
                    const auto decoded = ee::decode_vu_cop2_transfer(raw);
                    if (!decoded || decoded->op != operations[index] ||
                        decoded->gpr != rt || decoded->reg != reg ||
                        decoded->interlocked != interlocked)
                    {
                        return 18;
                    }
                    for (unsigned bit = 1; bit <= 10; ++bit)
                    {
                        if (ee::decode_vu_cop2_transfer(raw | (1u << bit)))
                        {
                            return 19;
                        }
                    }
                }
            }
        }
    }
    // The caller explicitly forwards the primary M latch at an EE
    // access boundary; no autonomous EE cycle or arbitration is inferred.
    state = {};
    context = {};
    context.micro_active = true;
    ee::s_vu_external_inputs m_input{};
    m_input.primary_m_release = true;
    if (transfer(6,2,2,true).outcome != o::wait_m_release ||
        !ee::execute_vu_micro_pair(state,memory,unit,0x8000033cu,0x200002ffu,false,m_input))
    {
        return 20;
    }
    context.m_release = state.m_release;
    if (!context.m_release || transfer(6,2,2,true).outcome != o::completed ||
        transfer(2,2,2,true).outcome != o::wait_completion ||
        !ee::execute_vu_micro_pair(state,memory,unit,0x8000033cu,0x400002ffu) ||
        !ee::execute_vu_micro_pair(state,memory,unit,0x8000033cu,0x2ffu))
    {
        return 21;
    }
    context.micro_active = !state.cursor.stopped;
    context.m_release = state.m_release;
    if (context.micro_active || context.m_release ||
        transfer(2,2,2,true).outcome != o::completed)
    {
        return 22;
    }
    return 0;
}
