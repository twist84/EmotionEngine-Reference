#include <ee_reference/mdebug.hpp>

namespace elf = ee_reference::elf;

template<std::size_t t_size>
constexpr void put(std::array<std::uint8_t, t_size>& bytes, std::size_t offset, std::uint32_t word)
{
    for (unsigned i = 0; i < 4; ++i)
    {
        bytes[offset + i] = static_cast<std::uint8_t>(word >> (8u * i));
    }
}

int main()
{
    std::array<std::uint8_t, 192> bytes{};
    put(bytes, 16, 0x01007009u);
    put(bytes, 16 + 24, 1);
    put(bytes, 16 + 28, 112);
    put(bytes, 16 + 32, 1);
    put(bytes, 16 + 36, 164);
    put(bytes, 112, 0x100000u);
    put(bytes, 112 + 32, 64);
    put(bytes, 112 + 36, 0x001f001du);
    put(bytes, 164, 4);
    put(bytes, 168, 0x100000u);
    put(bytes, 172, (0x8f324u << 12) | (1u << 6) | 6u);
    const auto debug = elf::c_mdebug::open(bytes, 16, 160);
    if (!debug || debug->header().version_stamp != 0x100u)
    {
        return 1;
    }
    const auto symbol = debug->symbol(false, 0);
    const auto procedure = debug->procedure(0);
    if (!symbol || !procedure || symbol->type() != 6 || symbol->storage_class() != 1 ||
        symbol->stabs_code() != 0x24u || procedure->address != symbol->value ||
        procedure->frame_size_raw != 64 || procedure->return_register_raw != 31 ||
        debug->symbol(false, 1) || debug->procedure(1))
    {
        return 2;
    }
    put(bytes, 16 + 32, 0xffffffffu);
    if (elf::c_mdebug::open(bytes, 16, 160) ||
        elf::c_mdebug::open(bytes, 16, 95) ||
        elf::c_mdebug::open(bytes, 0, 160))
    {
        return 3;
    }
    return 0;
}
