#include <ee_reference/version.hpp>
#include <ee_reference/disassembly.hpp>
#include <ee_reference/device_streams.hpp>
#include <ee_reference/irx.hpp>
#include <ee_reference/sony_relocations.hpp>
#include <ee_reference/vu_micro_execution.hpp>
#include <ee_reference/vu_cop2_transfer.hpp>

namespace ee = ee_reference;
static_assert(ee::version_string == "0.1.0");
static_assert(ee::interface_version == 1);
static_assert(ee::interchange_version == 1);
static_assert(ee::all_instructions().size() == 551);
static_assert(ee::devices::all_dma_kinds().size() == 8);
static_assert(ee::elf::all_elf_layouts().size() == 8);

int main()
{
    const auto decoded = ee::decode_ee(0x1043ffffu);
    if (!decoded.instruction || decoded.instruction->name != "beq")
    {
        return 1;
    }
    // Exercise installed/embedded public execution headers without
    // any private source-tree includes, CLI or third-party runtime.
    ee::s_vu_micro_state state{};
    std::array<ee::s_vu_vector,256> memory{};
    constexpr auto unit = ee::e_vu_unit::vu0;
    state.timed.registers.vf[1][0] = 0x40000000u;
    state.timed.registers.vf[2][0] = 0x40400000u;
    constexpr unsigned add = 0x28u | (8u << 21u) | (1u << 11u) |
        (2u << 16u) | (3u << 6u);
    if (!ee::execute_vu_micro_pair(state,memory,unit,0x8000033cu,add) ||
        state.timed.registers.read_vf(3)[0] != 0u ||
        !ee::advance_vu_micro_memory(state,memory,unit,3u) ||
        state.timed.registers.read_vf(3)[0] != 0x40a00000u)
    {
        return 2;
    }
    const auto transfer = ee::execute_vu_cop2_transfer(state,unit,
        0x48221800u,{});
    return transfer.outcome == ee::e_vu_cop2_outcome::completed &&
        transfer.gpr && (*transfer.gpr)[0] == 0x40a00000u ? 0 : 3;
}
