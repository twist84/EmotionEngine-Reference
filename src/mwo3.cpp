#include "cli_output.hpp"

#include <ee_reference/mwo3_json.hpp>
#include <ee_reference/mwo_header_json.hpp>
#include <ee_reference/mwo3_entries_json.hpp>
#include <ee_reference/overlay_inventory_json.hpp>

#include <fstream>
#include <iostream>
#include <locale>
#include <vector>

namespace elf = ee_reference::elf;

int inspect_overlays(int argc,char** argv)
{
    if (argc < 3 || argc > 130)
    {
        return 1;
    }
    std::uint64_t remaining=256ULL*1024ULL*1024ULL;
    std::vector<std::vector<std::uint8_t>> storage;
    storage.reserve(static_cast<std::size_t>(argc-2));
    std::vector<ee_reference::analysis::s_overlay_input> inputs;
    for (int i=2;i<argc;++i)
    {
        std::ifstream stream(argv[i],std::ios::binary|std::ios::ate);
        const auto end=stream.tellg();
        if (!stream || end<std::streampos{0} ||
            static_cast<std::uint64_t>(static_cast<std::streamoff>(end))>remaining)
        {
            std::cerr << "error: overlay input unavailable or aggregate byte limit exceeded\n";
            return 2;
        }
        const auto size=static_cast<std::size_t>(static_cast<std::streamoff>(end));
        remaining-=size;
        auto& bytes=storage.emplace_back(size);
        stream.seekg(0);
        if (!stream || (size!=0u && !stream.read(reinterpret_cast<char*>(bytes.data()),
            static_cast<std::streamsize>(size))))
        {
            std::cerr << "error: overlay input read failed\n";
            return 2;
        }
        inputs.push_back({static_cast<std::uint64_t>(i-2),bytes});
    }
    const auto report=ee_reference::analysis::observe_overlay_inventory(inputs);
    if (!report)
    {
        std::cerr << "error: invalid overlay inventory or exceeded observation budget\n";
        return 3;
    }
    std::cout.imbue(std::locale::classic());
    return ee_reference::analysis::write_overlay_inventory_json(std::cout,*report)?0:4;
}

static int run_cli(int argc, char** argv)
{
    if (argc >= 2 && std::string_view(argv[1]) == "--overlays")
    {
        return inspect_overlays(argc,argv);
    }
    int status = 1;
    const bool neutral = argc == 3 && std::string_view(argv[1]) == "--observe-header";
    const bool entries = argc == 3 && std::string_view(argv[1]) == "--entries";
    if (argc != 2 && !neutral && !entries)
    {
        std::cerr << "usage: ee-mwo3 [--observe-header|--entries] <overlay-file>\n       ee-mwo3 --overlays <overlay-file>...\n";
    }
    else
    {
        std::ifstream stream(argv[neutral || entries ? 2 : 1],std::ios::binary | std::ios::ate);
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
            else if (neutral)
            {
                const auto header = elf::observe_mwo_header(bytes);
                if (!header)
                {
                    std::cerr << "error: invalid or truncated MWo header\n";
                }
                else
                {
                    std::cout.imbue(std::locale::classic());
                    if (elf::write_mwo_header_json(std::cout,*header))
                    {
                        status = 0;
                    }
                }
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
                else if (entries)
                {
                    const auto report = elf::observe_mwo3_entries(*image);
                    if (!report)
                    {
                        std::cerr << "error: invalid text coordinates or exceeded observation budget\n";
                    }
                    else
                    {
                        std::cout.imbue(std::locale::classic());
                        if (elf::write_mwo3_entries_json(std::cout,*report))
                        {
                            status=0;
                        }
                    }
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

int main(int argc, char** argv)
{
    return ee_reference::cli::complete_stdout(run_cli(argc, argv), argc >= 2 && std::string_view(argv[1]) == "--overlays" ? 4 : 1);
}
