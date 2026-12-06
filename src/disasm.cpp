#include <ee_reference/disassembly.hpp>

#include <charconv>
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

int usage()
{
    std::cerr << "Usage: ee-disasm [--json] [--pc ADDRESS] ee WORD\n"
              << "       ee-disasm [--json] [--pc ADDRESS] vu0|vu1 LOWER UPPER\n"
              << "Numbers: decimal or 0x-prefixed hexadecimal; VU PC is a byte address.\n";
    return 2;
}
}

int main(int argc, char** argv)
{
    ee::s_disassembly_options options{};
    bool json = false;
    int index = 1;
    for (; index < argc; ++index)
    {
        const std::string_view argument = argv[index];
        if (argument == "--json")
        {
            json = true;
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
            std::cout << ee::disassembly_json(line) << '\n';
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
        std::cout << "{\"unit\":" << ee::quote_json(mode)
                  << ",\"control_bits\":" << pair.control_bits
                  << ",\"upper\":" << ee::disassembly_json(upper_line)
                  << ",\"lower\":" << ee::disassembly_json(lower_line) << "}\n";
    }
    else
    {
        std::cout << mode << " upper control bits: " << ee::hex_word(pair.control_bits) << '\n';
        print_line(upper_line);
        print_line(lower_line);
    }
    return 0;
}
