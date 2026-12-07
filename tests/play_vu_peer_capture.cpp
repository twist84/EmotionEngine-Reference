// Original adapter against the pinned external Play! test VM, no peer code copied.
#include "TestVm.h"
#include "FpUtils.h"
#include "peer_vu_capture_protocol.hpp"

#include <bit>
#include <cfenv>
#include <cstring>
#include <memory>

namespace capture = peer_vu_capture;

int main()
{
    static_assert(std::endian::native == std::endian::little);
    if (std::fesetround(FE_TOWARDZERO) != 0)
    {
        return 4;
    }
    FpUtils::SetDenormalHandlingMode();
    auto vm = std::make_unique<CTestVm>();
    return capture::run([&](const capture::s_case& item,capture::t_snapshot& result)
    {
        vm->Reset();
        auto& state = vm->m_cpu.m_State;
        for (unsigned reg = 1u; reg < 4u; ++reg)
        {
            auto& vf = state.nCOP2[reg];
            vf.nV0 = item.vf[reg][0];
            vf.nV1 = item.vf[reg][1];
            vf.nV2 = item.vf[reg][2];
            vf.nV3 = item.vf[reg][3];
        }
        for (unsigned i = 0u; i < capture::pairs; ++i)
        {
            const std::array<std::uint32_t,2> pair{capture::lower_nop,capture::upper_at(item,i)};
            std::memcpy(vm->m_microMem+i*8u,pair.data(),8u);
        }
        state.nPC = 0u;
        for (unsigned i = 0u; i < 4u && state.nHasException == 0u; ++i)
        {
            vm->m_executor.Execute(100);
        }
        // E plus its delay pair must reach the exact end; quota exhaustion
        // or an early fault is not a completed observation.
        if (state.nHasException != MIPS_EXCEPTION_VU_EBIT || state.nPC != capture::pairs*8u)
        {
            return false;
        }
        for (unsigned reg = 0u; reg < 4u; ++reg)
        {
            const auto& vf = state.nCOP2[reg];
            result[reg] = {vf.nV0,vf.nV1,vf.nV2,vf.nV3};
        }
        return true;
    });
}
