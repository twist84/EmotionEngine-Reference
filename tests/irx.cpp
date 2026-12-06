#include <ee_reference/irx.hpp>

#include <array>

namespace elf = ee_reference::elf;

template<std::size_t t_size>
void put(std::array<std::uint8_t, t_size>& bytes, std::size_t offset, std::uint32_t value)
{
    for (unsigned i = 0; i < 4; ++i)
    {
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (8u * i));
    }
}

int main()
{
    std::array<std::uint8_t, 44> imports{};
    put(imports, 0, elf::irx_import_magic);
    put(imports, 4, 0x12345678u);
    put(imports, 8, 0x00010102u);
    for (unsigned i = 0; i < 8; ++i)
    {
        imports[12 + i] = static_cast<std::uint8_t>("abcdefgh"[i]);
    }
    put(imports, 20, 0x03e00008u);
    put(imports, 24, 0x2400ffffu);
    put(imports, 28, 0x08001234u);
    put(imports, 32, 0x24000004u);
    const auto imp = elf::parse_irx_library(imports);
    if (!imp || imp->name != "abcdefgh" || imp->version != 0x0102u ||
        imp->mode != 1u || imp->next_raw != 0x12345678u || imp->entry_count != 2 ||
        imp->byte_size != 44 || imp->import_stub(0)->ordinal != 65535u ||
        imp->import_stub(1)->ordinal != 4u || imp->import_stub(2) || imp->export_address(0))
    {
        return 1;
    }
    for (std::size_t size = 0; size < imports.size(); ++size)
    {
        if (elf::parse_irx_library(std::span<const std::uint8_t>(imports).first(size)))
        {
            return 2;
        }
    }
    if (elf::parse_irx_library(imports, 1))
    {
        return 3;
    }
    put(imports, 24, 0x24010004u);
    if (elf::parse_irx_library(imports))
    {
        return 4;
    }
    std::array<std::uint8_t, 32> exports{};
    put(exports, 0, elf::irx_export_magic);
    exports[12] = 'x';
    put(exports, 20, 0x100u);
    put(exports, 24, 0x200u);
    const auto exp = elf::parse_irx_library(exports);
    if (!exp || exp->entry_count != 2 || exp->name != "x" ||
        exp->export_address(1) != 0x200u || exp->import_stub(0) || exp->export_address(2))
    {
        return 5;
    }
    put(exports, 28, 0x300u);
    if (elf::parse_irx_library(exports))
    {
        return 6;
    }
    return 0;
}
