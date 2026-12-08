// Optional code-review witness. Report observed overlap/selector behavior;
// do not require the current questionable result to remain unchanged.
#include <ee_reference/vif_execution.hpp>
#include <ee_reference/vu_local_execution.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <span>

int main()
{
    using namespace ee_reference;
    using namespace ee_reference::devices;
    std::array<t_vif_vector,256> data{};
    std::array<t_vif_micro_pair,512> micro{};
    s_vif_packet_state state{};
    constexpr std::array<std::uint32_t,5> words{
        0x4a020001u,0x11111111u,0x22222222u,0x33333333u,0x44444444u};
    std::array<std::uint8_t,20> snapshot{};
    for (std::size_t i=0u;i<words.size();++i)
    {
        for (unsigned j=0u;j<4u;++j)
        {
            snapshot[i*4u+j]=static_cast<std::uint8_t>(words[i]>>(8u*j));
        }
    }
    // uint8_t is the byte representation type on the tested platforms.
    auto* storage=reinterpret_cast<std::uint8_t*>(micro.data());
    std::copy(snapshot.begin(),snapshot.end(),storage);
    auto control=micro;
    auto control_state=state;
    const std::span<const std::uint8_t> input(storage,snapshot.size());
    const auto reference=retire_vif_packet(snapshot,0u,control_state,e_vif_unit::vif0,data,control);
    const auto actual=retire_vif_packet(input,0u,state,e_vif_unit::vif0,data,micro);
    std::cout << "MPG control=" << bool(reference) << " alias=" << bool(actual) << std::hex
        << " expected=" << control[2][0] << ',' << control[2][1]
        << " actual=" << micro[2][0] << ',' << micro[2][1] << '\n';
    const auto invalid=project_vu_memory_address(static_cast<e_vu_unit>(2),0);
    const auto bad_policy=project_vu_memory_address(e_vu_unit::vu0,0,
        static_cast<e_vu_address_policy>(2));
    std::cout << "invalid unit maps local=" << (invalid.region==e_vu_address_region::local)
        << " invalid policy maps local=" << (bad_policy.region==e_vu_address_region::local) << '\n';
    // Require the separate-input control only. An overlap fix may either
    // preserve the staged result or explicitly refuse the aliasing input.
    return reference && control[1]==t_vif_micro_pair{words[1],words[2]} &&
        control[2]==t_vif_micro_pair{words[3],words[4]} ? 0 : 1;
}
