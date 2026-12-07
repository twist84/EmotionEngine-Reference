#include <ee_reference/vu_micro_execution.hpp>
#include "peer_vu_capture_protocol.hpp"

namespace ee = ee_reference;
namespace capture = peer_vu_capture;

int main()
{
    return capture::run([](const capture::s_case& item,capture::t_snapshot& result)
    {
        ee::s_vu_micro_state state{};
        auto& regs = state.timed.registers;
        for (unsigned reg = 0u; reg < 4u; ++reg)
        {
            regs.vf[reg] = item.vf[reg];
        }
        std::array<ee::s_vu_vector,1024> memory{};
        for (unsigned i = 0u; i < capture::pairs; ++i)
        {
            const auto issued = ee::execute_vu_micro_pair(state,memory,ee::e_vu_unit::vu1,
                capture::lower_nop,capture::upper_at(item,i));
            if (!issued || issued->stall != 0u || state.cursor.stopped != (i == capture::pairs-1u))
            {
                return false;
            }
        }
        for (unsigned reg = 0u; reg < 4u; ++reg)
        {
            result[reg] = regs.read_vf(reg);
        }
        return true;
    });
}
