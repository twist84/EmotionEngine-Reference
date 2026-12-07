#include <ee_reference/mwo3_json.hpp>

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
        std::cerr << "usage: ee-mwo3 <overlay-file>\n";
    }
    else
    {
        std::ifstream stream(argv[1],std::ios::binary | std::ios::ate);
        const auto end = stream.tellg();
        constexpr std::uint64_t max_file_bytes = 256ULL * 1024ULL * 1024ULL;
        if (!stream || end < std::streampos{0} ||
            static_cast<std::uint64_t>(static_cast<std::streamoff>(end)) > max_file_bytes)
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
                const auto image = elf::read_mwo3(bytes);
                if (!image)
                {
                    const char* reason = "invalid payload size";
                    switch (image.error())
                    {
                    case elf::e_mwo3_error::short_header: reason = "truncated header"; break;
                    case elf::e_mwo3_error::bad_magic: reason = "bad magic"; break;
                    case elf::e_mwo3_error::payload_size: break;
                    }
                    std::cerr << "error: " << reason << '\n';
                }
                else
                {
                    std::cout.imbue(std::locale::classic());
                    if (elf::write_mwo3_json(std::cout,*image))
                    {
                        status = 0;
                    }
                }
            }
        }
    }
    return status;
}
