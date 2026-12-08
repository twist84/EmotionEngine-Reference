#include "cli_output.hpp"

#include <ee_reference/toolchain_json.hpp>
#include <ee_reference/dwarf1_json.hpp>
#include <ee_reference/dwarf1_associations_json.hpp>

#include <fstream>
#include <iostream>
#include <locale>
#include <vector>

namespace elf = ee_reference::elf;

static int run_cli(int argc, char** argv)
{
    int status = 1;
    const bool associations=argc==3 && std::string_view(argv[1])=="--dwarf1-associations";
    const bool dwarf1=associations || (argc==3 && std::string_view(argv[1])=="--dwarf1");
    if (argc != 2 && !dwarf1)
    {
        std::cerr << "usage: ee-toolchain [--dwarf1|--dwarf1-associations] <elf-file>\n";
    }
    else
    {
        std::ifstream stream(argv[dwarf1 ? 2 : 1],std::ios::binary | std::ios::ate);
        const auto end = stream.tellg();
        constexpr std::uint64_t max_bytes = 256ULL * 1024ULL * 1024ULL;
        if (!stream || end < std::streampos{0} ||
            static_cast<std::uint64_t>(static_cast<std::streamoff>(end)) > max_bytes)
        {
            std::cerr << "error: cannot open input or file exceeds 256 MiB\n";
        }
        else
        {
            const auto size = static_cast<std::size_t>(static_cast<std::streamoff>(end));
            std::vector<std::uint8_t> bytes(size);
            stream.seekg(0);
            if (!stream || (size != 0u && !stream.read(reinterpret_cast<char*>(bytes.data()),
                static_cast<std::streamsize>(size))))
            {
                std::cerr << "error: input read failed\n";
            }
            else
            {
                const auto file = elf::c_file::open(bytes);
                if (!file)
                {
                    std::cerr << "error: " << elf::error_name(file.error().code) << '\n';
                }
                else if (dwarf1)
                {
                    const auto debug=elf::observe_dwarf1(*file);
                    if (!debug)
                    {
                        std::cerr << "error: invalid or excessive DWARF1 data at file offset "
                            << debug.error().offset << '\n';
                    }
                    else
                    {
                        std::cout.imbue(std::locale::classic());
                        if (associations ? elf::write_dwarf1_associations_json(std::cout,*debug) :
                            elf::write_dwarf1_json(std::cout,*debug))
                        {
                            status=0;
                        }
                    }
                }
                else
                {
                    const auto observations = elf::observe_toolchain(*file);
                    if (!observations)
                    {
                        std::cerr << "error: invalid or excessive ELF comment metadata\n";
                    }
                    else
                    {
                        std::cout.imbue(std::locale::classic());
                        if (elf::write_toolchain_json(std::cout,*observations))
                        {
                            status = 0;
                        }
                    }
                }
            }
        }
    }
    return status;
}

int main(int argc, char** argv)
{
    return ee_reference::cli::complete_stdout(run_cli(argc, argv));
}
