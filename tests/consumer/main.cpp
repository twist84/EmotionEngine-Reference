#include <ee_reference/version.hpp>
#include <ee_reference/disassembly.hpp>
#include <ee_reference/device_streams.hpp>
#include <ee_reference/irx.hpp>
#include <ee_reference/sony_relocations.hpp>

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
    return decoded.instruction && decoded.instruction->name == "beq" ? 0 : 1;
}
