#include "cli_output.hpp"

#include <ee_reference/function_fingerprint_json.hpp>
#include <ee_reference/symbol_ranges_json.hpp>
#include <ee_reference/symbol_coverage_json.hpp>
#include <ee_reference/function_matching_json.hpp>

#include <array>
#include <charconv>
#include <fstream>
#include <iostream>
#include <locale>
#include <vector>

namespace ee = ee_reference;

std::optional<std::uint32_t> parse_number(std::string_view s)
{
    std::uint32_t value = 0u;
    int base = 10;
    if (s.starts_with("0x") || s.starts_with("0X"))
    {
        s.remove_prefix(2u);
        base = 16;
    }
    const auto parsed = std::from_chars(s.data(),s.data() + s.size(),value,base);
    if (s.empty() || parsed.ec != std::errc{} || parsed.ptr != s.data() + s.size())
    {
        return {};
    }
    return value;
}

int match_objects(const char* left,const char* right)
{
    constexpr std::uint64_t max_bytes=256ULL*1024ULL*1024ULL;
    std::uint64_t remaining=max_bytes;
    std::array<std::vector<std::uint8_t>,2> storage;
    const std::array paths{left,right};
    for (std::size_t i=0u;i<paths.size();++i)
    {
        std::ifstream input(paths[i],std::ios::binary|std::ios::ate);
        const auto length=input.tellg();
        if (!input || length<std::streampos{0} ||
            static_cast<std::uint64_t>(static_cast<std::streamoff>(length))>remaining)
        {
            std::cerr << "error: input unavailable or exceeds aggregate limit\n";
            return 2;
        }
        auto& bytes=storage[i];
        bytes.resize(static_cast<std::size_t>(static_cast<std::streamoff>(length)));
        remaining-=bytes.size();
        input.seekg(0);
        if (!input || (!bytes.empty() && !input.read(reinterpret_cast<char*>(bytes.data()),
            static_cast<std::streamsize>(bytes.size()))))
        {
            return 2;
        }
    }
    const auto a=ee::elf::c_file::open(storage[0]),b=ee::elf::c_file::open(storage[1]);
    if (!a || !b)
    {
        std::cerr << "error: malformed object input\n";
        return 3;
    }
    const auto report=ee::analysis::match_declared_functions(*a,*b);
    if (!report)
    {
        std::cerr << "error: unsupported, malformed or excessive function matching input\n";
        return 4;
    }
    std::cout.imbue(std::locale::classic());
    return ee::analysis::write_function_matches_json(std::cout,*report)?0:5;
}

static int run_cli(int argc, char** argv)
{
    if (argc==4 && std::string_view(argv[1])=="--match")
    {
        return match_objects(argv[2],argv[3]);
    }
    const bool coverage = argc == 3 && std::string_view(argv[1]) == "--coverage";
    const bool symbols = coverage || (argc == 3 && std::string_view(argv[1]) == "--symbols");
    if (argc != 5 && !symbols)
    {
        std::cerr << "usage: ee-fingerprint <elf-relocatable> <section-index> <byte-offset> <byte-size>\n       ee-fingerprint --symbols <elf-file>\n       ee-fingerprint --coverage <elf-file>\n       ee-fingerprint --match <left-object> <right-object>\n";
        return 1;
    }
    const auto section = symbols ? std::optional<std::uint32_t>{} : parse_number(argv[2]);
    const auto offset = symbols ? std::optional<std::uint32_t>{} : parse_number(argv[3]);
    const auto size = symbols ? std::optional<std::uint32_t>{} : parse_number(argv[4]);
    if (!symbols && (!section || !offset || !size))
    {
        std::cerr << "error: invalid numeric range\n";
        return 1;
    }
    std::ifstream input(argv[symbols ? 2 : 1],std::ios::binary | std::ios::ate);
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
    if (symbols)
    {
        const auto ranges = ee::analysis::observe_symbol_ranges(*file);
        if (!ranges)
        {
            std::cerr << "error: unsupported, malformed or excessive symbol ranges\n";
            return 4;
        }
        std::cout.imbue(std::locale::classic());
        if (coverage)
        {
            const auto report = ee::analysis::observe_symbol_coverage(*ranges);
            if (!report)
            {
                std::cerr << "error: invalid or excessive interval coverage\n";
                return 4;
            }
            return ee::analysis::write_symbol_coverage_json(std::cout,*ranges,*report) ? 0 : 5;
        }
        return ee::analysis::write_symbol_ranges_json(std::cout,*ranges) ? 0 : 5;
    }
    const auto fingerprint = ee::analysis::fingerprint_function_range(*file,*section,*offset,*size);
    if (!fingerprint)
    {
        using e = ee::analysis::e_fingerprint_error;
        std::string_view message = "unknown fingerprint error";
        switch (fingerprint.error())
        {
        case e::unsupported_file: message = "unsupported file kind"; break;
        case e::invalid_range: message = "invalid executable section range"; break;
        case e::work_limit: message = "fingerprint work limit"; break;
        case e::malformed_relocation: message = "malformed relocation"; break;
        case e::unsupported_relocation: message = "unsupported relocation"; break;
        case e::conflicting_relocation: message = "conflicting relocation"; break;
        }
        std::cerr << "error: " << message << '\n';
        return 4;
    }
    std::cout.imbue(std::locale::classic());
    return ee::analysis::write_function_fingerprint_json(std::cout,*fingerprint) ? 0 : 5;
}

int main(int argc, char** argv)
{
    return ee_reference::cli::complete_stdout(run_cli(argc, argv), 5);
}
