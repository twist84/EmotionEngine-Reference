#include "cli_output.hpp"

#include <ee_reference/indirect_provenance_json.hpp>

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

static int run_cli(int argc, char** argv)
{
    const bool indirect = argc > 1 && std::string_view(argv[1]) == "--indirect";
    const bool dependencies = argc > 1 && std::string_view(argv[1]) == "--dependencies";
    const int first = indirect || dependencies ? 3 : 2;
    constexpr int max_entries = 64;
    if ((!dependencies && argc != first + 1 && argc != first + 2) ||
        (dependencies && (argc < first + 1 || argc > first + max_entries)))
    {
        std::cerr << "usage: ee-data-flow FILE ENTRY [GP]\n"
            << "       ee-data-flow --indirect FILE ENTRY [GP]\n"
            << "       ee-data-flow --dependencies FILE ENTRY [ENTRY ...]\n";
        return 1;
    }
    const auto entry = parse_number(argv[first]);
    const auto gp = !dependencies && argc == first + 2 ?
        parse_number(argv[first+1]) : std::optional<std::uint32_t>{};
    if (!entry || (!dependencies && argc == first + 2 && !gp))
    {
        std::cerr << "error: invalid entry or GP\n";
        return 1;
    }
    std::vector<std::uint32_t> entries;
    if (dependencies)
    {
        for (int i = first; i < argc; ++i)
        {
            const auto value = parse_number(argv[i]);
            if (!value)
            {
                std::cerr << "error: invalid candidate entry\n";
                return 1;
            }
            entries.push_back(*value);
        }
    }
    std::ifstream input(argv[first-1], std::ios::binary | std::ios::ate);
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
    if (indirect || dependencies)
    {
        namespace a = ee::analysis;
        constexpr std::string_view errors[]{"unsupported file","unaligned entry","unmapped entry",
            "node limit","work limit","mapping limit","site limit"};
        if (indirect)
        {
            const auto report = a::inspect_indirect_provenance(*file,*entry,gp);
            if (!report)
            {
                std::cerr << "error: " << errors[static_cast<unsigned>(report.error())] << '\n';
                return 4;
            }
            std::cout.imbue(std::locale::classic());
            return a::write_indirect_provenance_json(std::cout,*report) ? 0 : 5;
        }
        // Separate per-entry and aggregate limits; do not reset the total
        // budget when an address is repeated as a distinct candidate.
        a::s_indirect_provenance_limits remaining{16384u,262144u,16000000u,16384u};
        const a::s_indirect_provenance_limits per_entry{};
        std::vector<a::s_indirect_provenance> reports;
        reports.reserve(entries.size());
        for (const auto candidate : entries)
        {
            const a::s_indirect_provenance_limits limits{
                std::min(remaining.nodes,per_entry.nodes),std::min(remaining.work,per_entry.work),
                std::min(remaining.mapping_work,per_entry.mapping_work),std::min(remaining.sites,per_entry.sites)};
            auto report = a::inspect_indirect_provenance(*file,candidate,{},limits);
            if (!report)
            {
                std::cerr << "error: " << errors[static_cast<unsigned>(report.error())] << '\n';
                return 4;
            }
            remaining.nodes -= report->linked.flow.nodes.size();
            remaining.work -= report->linked.flow.work;
            remaining.mapping_work -= report->linked.mapping_work + report->additional_mapping_work;
            remaining.sites -= report->sites.size();
            reports.push_back(std::move(*report));
        }
        std::vector<a::s_indirect_candidate_input> candidates;
        for (const auto& report : reports)
        {
            candidates.push_back({0u,std::cref(report),true});
        }
        const auto graph = a::observe_indirect_dependencies(candidates);
        if (!graph)
        {
            std::cerr << "error: dependency limit or invalid evidence\n";
            return 4;
        }
        std::cout.imbue(std::locale::classic());
        return a::write_indirect_dependencies_json(std::cout,candidates,*graph) ? 0 : 5;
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

int main(int argc, char** argv)
{
    return ee_reference::cli::complete_stdout(run_cli(argc, argv), 5);
}
