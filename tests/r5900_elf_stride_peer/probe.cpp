// Original shared projection of valid ELF symbol records.
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string_view>
#include <vector>

#if defined(REFERENCE_ELF)
#include <ee_reference/elf.hpp>
#else
#include "elf_loader.h"
#endif

namespace
{
void emit(std::size_t index, std::string_view name, std::uint32_t value,
    std::uint32_t size, bool function, bool undefined)
{
    std::cout << index << '\t' << (name.empty() ? "-" : name)
              << '\t' << value << '\t' << size << '\t'
              << function << '\t' << undefined << '\n';
}
}

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        return 2;
    }
    std::ifstream stream(argv[1], std::ios::binary);
    if (!stream)
    {
        return 3;
    }
    const std::vector<std::uint8_t> bytes(
        (std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
#if defined(REFERENCE_ELF)
    const auto file = ee_reference::elf::c_file::open(bytes);
    if (!file)
    {
        return 4;
    }
    const auto count = file->symbol_count(3);
    if (!count)
    {
        return 5;
    }
    std::cout << file->header().entry << '\t' << file->header().machine
              << '\t' << *count << '\n';
    for (std::size_t index = 0; index < *count; ++index)
    {
        const auto sym = file->symbol(3, index);
        if (!sym)
        {
            return 6;
        }
        emit(index, sym->name, sym->value, sym->size,
            (sym->info & 15u) == 2, sym->shndx == 0);
    }
#else
    ee::elf_loader file;
    if (!file.load_buffer(bytes.data(), bytes.size()))
    {
        return 4;
    }
    std::cout << file.entry_point() << '\t' << file.machine()
              << '\t' << file.symbols().size() << '\n';
    for (std::size_t index = 0; index < file.symbols().size(); ++index)
    {
        const auto& sym = file.symbols()[index];
        emit(index, sym.name, sym.value, sym.size, sym.is_function, sym.is_undefined);
    }
#endif
    return std::cout ? 0 : 7;
}
