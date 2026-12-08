#include "cli_output.hpp"

#include <ee_reference/disassembly.hpp>
#include <ee_reference/ee_encoding_audit_json.hpp>
#include <ee_reference/primary_vu_json.hpp>

#include <charconv>
#include <array>
#include <fstream>
#include <iostream>
#include <system_error>

namespace ee = ee_reference;

namespace
{
bool parse_word(std::string_view text, std::uint32_t& word)
{
    int base = 10;
    if (text.starts_with("0x") || text.starts_with("0X"))
    {
        text.remove_prefix(2);
        base = 16;
    }
    if (text.empty())
    {
        return false;
    }
    const auto result = std::from_chars(text.data(), text.data() + text.size(), word, base);
    return result.ec == std::errc{} && result.ptr == text.data() + text.size();
}

void print_line(const ee::s_disassembly& line)
{
    std::cout << ee::hex_word(line.decoded.raw) << " ["
              << ee::selector_status_name(line.decoded.status) << "] " << line.text;
    if (!line.implicit_operands.empty())
    {
        std::cout << " ; implicit: " << line.implicit_operands;
    }
    if (line.decoded.instruction != nullptr)
    {
        const auto& instruction = *line.decoded.instruction;
        if (!instruction.effect_hints.empty())
        {
            std::cout << " ; hints: " << instruction.effect_hints;
        }
        if (instruction.review_required)
        {
            std::cout << " ; provisional";
        }
    }
    std::cout << '\n';
}

std::uint32_t read_word(const std::array<unsigned char, 8>& bytes, unsigned offset)
{
    return std::uint32_t{bytes[offset]} |
        (std::uint32_t{bytes[offset + 1]} << 8) |
        (std::uint32_t{bytes[offset + 2]} << 16) |
        (std::uint32_t{bytes[offset + 3]} << 24);
}

int disassemble_file(std::string_view mode, const char* path, ee::s_disassembly_options options)
{
    const bool scalar = mode == "ee";
    if (!scalar && mode != "vu0" && mode != "vu1")
    {
        std::cerr << "error: unknown file instruction domain\n";
        return 2;
    }
    const unsigned stride = scalar ? 4u : 8u;
    constexpr std::uint64_t max_records = 65536;
    const std::uint64_t limit = scalar ? 0x100000000ULL : mode == "vu0" ? 4096u : 16384u;
    options.vu_unit = mode == "vu1" ? ee::e_vu_unit::vu1 : ee::e_vu_unit::vu0;
    if (!options.pc || *options.pc % stride != 0 || *options.pc >= limit)
    {
        std::cerr << "error: invalid or missing aligned file PC\n";
        return 2;
    }
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input)
    {
        std::cerr << "error: cannot open file\n";
        return 1;
    }
    const auto end = input.tellg();
    if (end < std::streampos{0})
    {
        std::cerr << "error: invalid file size\n";
        return 1;
    }
    const auto size = static_cast<std::uint64_t>(static_cast<std::streamoff>(end));
    if (size % stride != 0 || size / stride > max_records || size > limit - *options.pc)
    {
        std::cerr << "error: incomplete instruction, record limit or PC range overflow\n";
        return 1;
    }
    input.seekg(0);
    if (!input)
    {
        std::cerr << "error: cannot seek file\n";
        return 1;
    }
    const auto base = *options.pc;
    for (std::uint64_t offset = 0; offset < size; offset += stride)
    {
        std::array<unsigned char, 8> bytes{};
        if (!input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(stride)))
        {
            std::cerr << "error: cannot read complete instruction\n";
            return 1;
        }
        options.pc = base + static_cast<std::uint32_t>(offset);
        const auto lower = read_word(bytes, 0);
        if (scalar)
        {
            std::cout << ee::disassembly_json(ee::disassemble(ee::decode_ee(lower), options), options.pc) << '\n';
        }
        else
        {
            std::cout << ee::vu_pair_json(ee::decode_vu_pair(lower, read_word(bytes, 4)), options) << '\n';
        }
        if (!std::cout)
        {
            std::cerr << "error: cannot write interchange record\n";
            return 1;
        }
    }
    return 0;
}

int usage()
{
    std::cerr << "Usage: ee-disasm [--json] [--pc ADDRESS] ee WORD\n"
              << "       ee-disasm [--json] [--pc ADDRESS] vu0|vu1 LOWER UPPER\n"
              << "       ee-disasm --encoding-audit-json ee WORD\n"
              << "       ee-disasm --encoding-inventory-json\n"
              << "       ee-disasm --primary-vu-inventory-json\n"
              << "       ee-disasm --encoding-context-json ee WORD [--delay-slot yes|no] [--base WORD]\n"
              << "       ee-disasm --jsonl --pc ADDRESS ee|vu0|vu1 --file FILE\n"
              << "Numbers: decimal or 0x-prefixed hexadecimal; VU PC is a byte address.\n";
    return 2;
}
}

static int run_cli(int argc, char** argv)
{
    if (argc > 1 && std::string_view(argv[1]) == "--primary-vu-inventory-json")
    {
        if (argc != 2)
        {
            return usage();
        }
        std::cout << ee::primary_vu_inventory_json() << '\n';
        return std::cout ? 0 : 1;
    }
    if (argc > 1 && std::string_view(argv[1]) == "--encoding-inventory-json")
    {
        if (argc != 2)
        {
            return usage();
        }
        std::cout << ee::ee_encoding_inventory_json() << '\n';
        return std::cout ? 0 : 1;
    }
    if (argc > 1 && std::string_view(argv[1]) == "--encoding-context-json")
    {
        std::uint32_t word = 0;
        if (argc < 4 || std::string_view(argv[2]) != "ee" || !parse_word(argv[3],word))
        {
            return usage();
        }
        ee::s_ee_encoding_context context{};
        for (int index = 4; index < argc; index += 2)
        {
            if (index + 1 >= argc)
            {
                return usage();
            }
            const std::string_view option = argv[index];
            const std::string_view value = argv[index + 1];
            if (option == "--delay-slot" && !context.in_delay_slot && (value == "yes" || value == "no"))
            {
                context.in_delay_slot = value == "yes";
            }
            else if (option == "--base" && !context.base_low32)
            {
                std::uint32_t base = 0;
                if (!parse_word(value,base))
                {
                    return usage();
                }
                context.base_low32 = base;
            }
            else
            {
                return usage();
            }
        }
        std::cout << ee::ee_encoding_context_json(word,context) << '\n';
        return std::cout ? 0 : 1;
    }
    if (argc > 1 && std::string_view(argv[1]) == "--encoding-audit-json")
    {
        std::uint32_t word = 0;
        if (argc != 4 || std::string_view(argv[2]) != "ee" || !parse_word(argv[3],word))
        {
            return usage();
        }
        std::cout << ee::ee_word_encoding_audit_json(word) << '\n';
        return std::cout ? 0 : 1;
    }
    ee::s_disassembly_options options{};
    bool json = false;
    bool jsonl = false;
    int index = 1;
    for (; index < argc; ++index)
    {
        const std::string_view argument = argv[index];
        if (argument == "--json")
        {
            json = true;
        }
        else if (argument == "--jsonl")
        {
            jsonl = true;
        }
        else if (argument == "--pc")
        {
            std::uint32_t pc = 0;
            if (++index >= argc || !parse_word(argv[index], pc))
            {
                return usage();
            }
            options.pc = pc;
        }
        else
        {
            break;
        }
    }
    if (index >= argc)
    {
        return usage();
    }
    const std::string_view mode = argv[index++];
    if (jsonl)
    {
        if (json || argc - index != 2 || std::string_view(argv[index]) != "--file")
        {
            return usage();
        }
        return disassemble_file(mode, argv[index + 1], options);
    }
    std::uint32_t lower = 0;
    if (mode == "ee")
    {
        if (argc - index != 1 || !parse_word(argv[index], lower))
        {
            return usage();
        }
        const auto line = ee::disassemble(ee::decode_ee(lower), options);
        if (json)
        {
            std::cout << ee::disassembly_json(line, options.pc) << '\n';
        }
        else
        {
            print_line(line);
        }
        return 0;
    }
    if (mode != "vu0" && mode != "vu1")
    {
        return usage();
    }
    std::uint32_t upper = 0;
    if (argc - index != 2 || !parse_word(argv[index], lower) || !parse_word(argv[index + 1], upper))
    {
        return usage();
    }
    options.vu_unit = mode == "vu0" ? ee::e_vu_unit::vu0 : ee::e_vu_unit::vu1;
    const auto pair = ee::decode_vu_pair(lower, upper);
    const auto upper_line = ee::disassemble(pair.upper, options);
    const auto lower_line = ee::disassemble(pair.lower, options);
    if (json)
    {
        std::cout << ee::vu_pair_json(pair, options) << '\n';
    }
    else
    {
        std::cout << mode << " upper control bits: " << ee::hex_word(pair.control_bits) << '\n';
        print_line(upper_line);
        print_line(lower_line);
    }
    return 0;
}

int main(int argc, char** argv)
{
    return ee_reference::cli::complete_stdout(run_cli(argc, argv));
}
