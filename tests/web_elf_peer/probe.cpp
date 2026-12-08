#include <ee_reference/r5900_elf_profile.hpp>

#include <fstream>
#include <iostream>
#include <iterator>
#ifndef NATIVE_ONLY
#include "elf.hpp"
#endif

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        return 1;
    }
    std::ifstream stream(argv[1], std::ios::binary);
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(stream), {}};
    const auto file = ee_reference::elf::c_file::open(bytes);
    if (!file)
    {
        return 2;
    }
    ee_reference::elf::c_name_lookup names;
    for (std::size_t index = 2u; index < 4u; ++index)
    {
        const auto row = ee_reference::elf::observe_r5900_section(*file, index, names);
        if (!row)
        {
            return 3;
        }
        std::cout << static_cast<unsigned>(row->mapping) << '\n';
    }
#ifndef NATIVE_ONLY
    const auto peer = recomp::Image::load(argv[1]);
    const auto [begin, end] = peer.text();
    std::cout << begin << '\n' << end << '\n' << peer.executable(0x1010u) << '\n';
#endif
    return 0;
}
