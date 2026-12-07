#include <ee_reference/ee_linked_data_flow_json.hpp>

#include <charconv>
#include <fstream>
#include <iostream>
#include <locale>

namespace ee = ee_reference;

std::optional<std::uint32_t> parse_number(std::string_view s)
{
    std::uint32_t value = 0;
    int base = 10;
    if (s.starts_with("0x") || s.starts_with("0X"))
    {
        s.remove_prefix(2);
        base = 16;
    }
    const auto parsed = std::from_chars(s.data(), s.data() + s.size(), value, base);
    if (s.empty() || parsed.ec != std::errc{} || parsed.ptr != s.data() + s.size())
    {
        return {};
    }
    return value;
}

int main(int argc, char** argv)
{
    if (argc != 3 && argc != 4)
    {
        std::cerr << "usage: ee-data-flow FILE ENTRY [GP]\n";
        return 1;
    }
    const auto entry = parse_number(argv[2]);
    const auto gp = argc == 4 ? parse_number(argv[3]) : std::optional<std::uint32_t>{};
    if (!entry || (argc == 4 && !gp))
    {
        std::cerr << "error: invalid entry or GP\n";
        return 1;
    }
    std::ifstream input(argv[1], std::ios::binary | std::ios::ate);
    const auto length = input.tellg();
    constexpr std::uint64_t max_bytes = 256ULL * 1024ULL * 1024ULL;
    if (!input || length < std::streampos{0} ||
        static_cast<std::uint64_t>(static_cast<std::streamoff>(length)) > max_bytes)
    {
        std::cerr << "error: input unavailable or exceeds limit\n";
        return 2;
    }
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(static_cast<std::streamoff>(length)));
    input.seekg(0);
    if (!input || (!bytes.empty() && !input.read(reinterpret_cast<char*>(bytes.data()),
        static_cast<std::streamsize>(bytes.size()))))
    {
        std::cerr << "error: input read failed\n";
        return 2;
    }
    const auto file = ee::elf::c_file::open(bytes);
    if (!file)
    {
        std::cerr << "error: " << ee::elf::error_name(file.error().code) << '\n';
        return 3;
    }
    const auto result = ee::analysis::inspect_ee_linked_data_flow(*file, *entry, gp);
    if (!result)
    {
        constexpr std::string_view errors[]{"unsupported file", "unaligned entry", "unmapped entry",
            "node limit", "work limit", "mapping limit"};
        std::cerr << "error: " << errors[static_cast<unsigned>(result.error())] << '\n';
        return 4;
    }
    std::cout.imbue(std::locale::classic());
    return ee::analysis::write_ee_linked_data_flow_json(std::cout, *result) ? 0 : 5;
}
