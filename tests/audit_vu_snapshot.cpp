// Optional audit witness. Run one mode per isolated process with
// bounds assertions or sanitizers. This is not a passing CTest case
// until malformed snapshot rejection has been implemented.
#include <ee_reference/vu_micro_execution.hpp>

#include <array>
#include <iostream>
#include <string_view>

int main(int argc,char** argv)
{
    namespace ee=ee_reference;
    if (argc!=2)
    {
        return 2;
    }
    const std::string_view mode=argv[1];
    ee::s_vu_micro_state state{};
    std::array<ee::s_vu_vector,256> memory{};
    constexpr auto unit=ee::e_vu_unit::vu0;
    if (mode=="valid" || mode=="unit")
    {
        const auto selected=mode=="unit"?static_cast<ee::e_vu_unit>(2):unit;
        const bool advanced=ee::advance_vu_micro_memory(state,memory,selected,1);
        const bool issued=ee::execute_vu_micro_pair(state,memory,selected,0x8000033cu,0x2ffu).has_value();
        std::cout << "advance=" << advanced << " issue=" << issued << " pc=" << state.cursor.pc << '\n';
        return 0;
    }
    if (mode=="vf" || mode=="issue-vf" || mode=="vf-boundary")
    {
        state.timed.pending[0].upper=ee::s_vu_vf_value{mode=="vf-boundary"?32u:65535u,15u,{1u,2u,3u,4u}};
    }
    else if (mode=="vi" || mode=="vi-boundary")
    {
        state.timed.pending[0].vi=ee::s_vu_vi_value{mode=="vi-boundary"?16u:65535u,42u};
    }
    else
    {
        return 2;
    }
    std::cout << "control=" << ee::valid_vu_micro_control(state,unit)
              << " stores=" << ee::valid_vu_store_queue(state,memory,unit) << std::endl;
    if (mode=="issue-vf")
    {
        std::cout << "issue=" << ee::execute_vu_micro_pair(state,memory,unit,0x8000033cu,0x2ffu).has_value() << '\n';
    }
    else
    {
        std::cout << "advance=" << ee::advance_vu_micro_memory(state,memory,unit,1) << '\n';
    }
    return 0;
}
