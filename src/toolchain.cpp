#include <ee_reference/toolchain_json.hpp>

#include <fstream>
#include <iostream>
#include <locale>
#include <vector>

namespace elf = ee_reference::elf;

int main(int argc,char** argv)
{
    int status = 1;
    if (argc != 2)
    {
        std::cerr << "usage: ee-toolchain <elf-file>\n";
    }
    else
    {
        std::ifstream stream(argv[1],std::ios::binary | std::ios::ate);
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
