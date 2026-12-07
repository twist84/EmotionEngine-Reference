#include <ee_reference/vu_micro_execution.hpp>
#include "peer_vu_capture_protocol.hpp"

namespace ee = ee_reference;
namespace capture = peer_vu_capture;

int main(int argc,char** argv)
{
    capture::e_mode mode{};
    if (!capture::capture_mode(argc,argv,mode))
    {
        return 4;
    }
    return capture::run([mode](const capture::s_case& item,capture::s_result& result)
    {
        ee::s_vu_micro_state state{};
        auto& regs = state.timed.registers;
        for (unsigned reg = 0u; reg < 4u; ++reg)
        {
            regs.vf[reg] = item.vf[reg];
        }
        if (mode == capture::e_mode::flags)
        {
            regs.write_vi(4u,0xffffu);
            for (unsigned reg = 5u; reg <= 7u; ++reg)
            {
                regs.write_vi(reg,0xa5a5u);
            }
        }
        if (mode == capture::e_mode::clip)
        {
            regs.write_vi(1u,0xa5a5u);
            for (unsigned reg = 4u; reg <= 7u; ++reg)
            {
                regs.write_vi(reg,0xa5a5u);
            }
        }
        std::array<ee::s_vu_vector,1024> memory{};
        for (unsigned i = 0u; i < capture::pair_count(mode); ++i)
        {
            const auto issued = ee::execute_vu_micro_pair(state,memory,ee::e_vu_unit::vu1,
                capture::lower_at(item,i,mode),capture::upper_at(item,i,mode));
            if (!issued || issued->stall != 0u || state.cursor.stopped != (i == capture::pair_count(mode)-1u))
            {
                return false;
            }
        }
        for (unsigned reg = 0u; reg < 4u; ++reg)
        {
            result.vf[reg] = regs.read_vf(reg);
        }
        if (mode == capture::e_mode::flags)
        {
            result.flags = {regs.read_vi(5u),regs.read_vi(6u),regs.read_vi(7u)};
        }
        if (mode == capture::e_mode::clip)
        {
            result.flags = {regs.read_vi(4u),regs.read_vi(5u),regs.read_vi(6u),regs.read_vi(7u),regs.read_vi(1u)};
        }
        return true;
    },mode);
}
