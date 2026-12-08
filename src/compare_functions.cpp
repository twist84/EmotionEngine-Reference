#include "cli_output.hpp"
#include "function_comparison_context.hpp"
#include "function_comparison_addresses.hpp"
#include "function_comparison_similarity.hpp"
#include "function_comparison_iteration.hpp"
#include "function_comparison_neighbourhood.hpp"
#include "function_comparison_structural.hpp"
#include "function_comparison_walk.hpp"
#include "function_comparison_graph_change.hpp"
#include "function_comparison_outgoing_observer.hpp"

#include <ee_reference/entry_audit.hpp>
#include <ee_reference/version.hpp>

#include <fstream>
#include <iostream>
#include <locale>
#include <map>
#include <vector>

namespace a = ee_reference::analysis;
namespace elf = ee_reference::elf;

namespace
{
constexpr std::size_t max_images = 8u, default_max_nodes = 256u;
constexpr std::size_t max_input = 256u * 1024u * 1024u;
constexpr std::size_t max_mapping_work = 16000000u, max_key_words = 32000000u;
using t_key = std::vector<std::uint32_t>;
struct s_member
{
    std::size_t image;
    std::uint32_t entry;
    bool pointer_only;
    std::vector<std::uint32_t> calls;
};
struct s_group
{
    using t_member = s_member;
    std::size_t words = 0u;
    std::map<t_key, std::vector<s_member>> exact;
};
struct s_image
{
    std::size_t retained = 0u, withheld = 0u, conflicts = 0u, eligible = 0u;
    std::vector<std::uint32_t> limited, incomplete;
};
using t_groups = std::map<t_key, s_group>;

bool collect(const elf::c_file& file, std::size_t image_index, s_image& image,
    t_groups& groups, std::size_t& key_budget, bool context, comparison_addresses::t_groups* addresses,
    comparison_addresses::t_strings& strings, std::size_t max_nodes)
{
    const auto audit = a::audit_entry_candidates(file, {}, a::e_pointer_scan_policy::include_mixed_wax);
    if (!audit)
    {
        return false;
    }
    image.retained = audit->retained;
    image.withheld = audit->withheld;
    image.conflicts = audit->conflicts;
    auto mapping_budget = max_nodes == default_max_nodes ? max_mapping_work : 2u * max_mapping_work;
    comparison_addresses::t_cache text_cache;
    const auto cost = std::size_t{file.header().phnum};
    for (const auto& entry : audit->records)
    {
        if (entry.disposition != a::e_entry_disposition::retain_candidate)
        {
            continue;
        }
        bool exhausted = false;
        const auto read = [&](std::uint32_t pc) -> std::optional<std::uint32_t>
        {
            if (mapping_budget < cost)
            {
                exhausted = true;
                return {};
            }
            mapping_budget -= cost;
            const auto mapped = a::map_executable(file, pc, 4u);
            return mapped ? std::optional<std::uint32_t>{elf::detail::u32(mapped->bytes, 0u)} : std::nullopt;
        };
        const auto flow = a::inspect_ee_flow(entry.address, read, {}, max_nodes,
            a::e_ee_flow_policy::intraprocedural_candidates);
        if (exhausted)
        {
            return false;
        }
        if (!flow)
        {
            (flow.error() == a::e_ee_flow_error::node_limit ? image.limited : image.incomplete).push_back(entry.address);
            continue;
        }
        const auto boundaries = a::observe_pointer_flow_boundaries(*flow);
        if (boundaries.unknown_selector || boundaries.recognized_stop || boundaries.missing ||
            boundaries.missing_delay || boundaries.complex_delay || boundaries.undefined_link)
        {
            image.incomplete.push_back(entry.address);
            continue;
        }
        std::map<std::uint32_t, std::uint32_t> indices;
        for (std::size_t i = 0u; i < flow->nodes.size(); ++i)
        {
            indices.emplace(flow->nodes[i].pc, static_cast<std::uint32_t>(i));
        }
        t_key shape, raw, calls;
        std::vector<std::size_t> offsets;
        if (!comparison_walk::serialize(*flow, indices, shape, raw, calls, offsets, context, addresses != nullptr))
        {
            return false;
        }
        if (shape.size() > key_budget || raw.size() > key_budget - shape.size())
        {
            return false;
        }
        key_budget -= shape.size() + raw.size();
        if (addresses && !comparison_addresses::collect(file, *flow, indices, shape, offsets,
            image_index, strings, text_cache, mapping_budget, key_budget, *addresses))
        {
            return false;
        }
        auto& group = groups[std::move(shape)];
        group.words = raw.size();
        group.exact[std::move(raw)].push_back({image_index, entry.address, entry.pointer_only, std::move(calls)});
        ++image.eligible;
    }
    return image.retained == image.eligible + image.limited.size() + image.incomplete.size();
}

void write_addresses(const std::vector<std::uint32_t>& entries)
{
    std::cout << '[';
    for (std::size_t i = 0u; i < entries.size(); ++i)
    {
        std::cout << (i ? "," : "") << entries[i];
    }
    std::cout << ']';
}

void write_report(const std::vector<s_image>& images, const t_groups& groups, bool context,
    const comparison_addresses::t_groups* addresses, std::size_t strings,
    const comparison_similarity::s_report* similarity, std::size_t max_nodes,
    const comparison_iteration::s_report* iteration,
    const comparison_neighbourhood::s_report* neighbourhood,
    const comparison_structural::s_report* structural,
    const comparison_graph_change::s_report* linear,
    const comparison_outgoing_observer::s_report* outgoing)
{
    std::cout << "{\"kind\":\"ee_discovered_function_comparison\",\"interchange_version\":"
              << ee_reference::interchange_version << ",\"max_nodes\":" << max_nodes << ",\"images\":[";
    for (std::size_t i = 0u; i < images.size(); ++i)
    {
        const auto& image = images[i];
        std::cout << (i ? "," : "") << "{\"image\":" << i << ",\"retained\":" << image.retained
                  << ",\"withheld\":" << image.withheld << ",\"conflicts\":" << image.conflicts
                  << ",\"eligible\":" << image.eligible << ",\"node_limited\":";
        write_addresses(image.limited);
        std::cout << ",\"incomplete\":";
        write_addresses(image.incomplete);
        std::cout << '}';
    }
    std::cout << "],\"groups\":[";
    bool first_group = true;
    for (const auto& [shape, group] : groups)
    {
        (void)shape;
        std::cout << (first_group ? "" : ",") << "{\"words\":" << group.words
                  << ",\"short\":" << (group.words < 4u ? "true" : "false") << ",\"exact_variants\":[";
        first_group = false;
        bool first_variant = true;
        for (const auto& [raw, members] : group.exact)
        {
            (void)raw;
            std::cout << (first_variant ? "" : ",") << '[';
            first_variant = false;
            bool first_member = true;
            for (const auto& member : members)
            {
                std::cout << (first_member ? "" : ",") << "{\"image\":" << member.image
                          << ",\"entry\":" << member.entry << ",\"pointer_only\":"
                          << (member.pointer_only ? "true" : "false") << '}';
                first_member = false;
            }
            std::cout << ']';
        }
        std::cout << "]}";
    }
    std::cout << ']';
    if (context)
    {
        comparison_context::write(std::cout, groups, images.size());
    }
    if (addresses)
    {
        comparison_addresses::write(std::cout, *addresses, strings);
    }
    if (similarity)
    {
        comparison_similarity::write(std::cout, *similarity);
    }
    if (iteration)
    {
        comparison_iteration::write(std::cout, *iteration);
    }
    if (neighbourhood)
    {
        comparison_neighbourhood::write(std::cout, *neighbourhood);
    }
    if (structural)
    {
        comparison_structural::write(std::cout, *structural);
    }
    if (linear)
    {
        comparison_graph_change::write(std::cout, *linear);
    }
    if (outgoing)
    {
        comparison_outgoing_observer::write(std::cout, *outgoing);
    }
    std::cout << "}\n";
}

int run_cli(int argc, char** argv)
{
    bool context = false, addresses = false, similar = false, iterate = false, neighbourhood = false, structural = false;
    bool linear = false, outgoing = false;
    std::size_t max_nodes = default_max_nodes;
    bool nodes_selected = false;
    int first_image = 1;
    for (; first_image < argc; ++first_image)
    {
        const std::string_view flag(argv[first_image]);
        if (flag == "--context" && !context)
        {
            context = true;
        }
        else if (flag == "--addresses" && !addresses)
        {
            addresses = true;
        }
        else if (flag == "--similar" && !similar)
        {
            similar = true;
        }
        else if (flag == "--iterate" && !iterate)
        {
            iterate = true;
        }
        else if (flag == "--neighbourhood" && !neighbourhood)
        {
            neighbourhood = true;
        }
        else if (flag == "--structural" && !structural)
        {
            structural = true;
        }
        else if (flag == "--linear" && !linear)
        {
            linear = true;
        }
        else if (flag == "--outgoing-observations" && !outgoing)
        {
            outgoing = true;
        }
        else if (flag.starts_with("--max-nodes="))
        {
            if (nodes_selected || (flag != "--max-nodes=256" && flag != "--max-nodes=512" &&
                flag != "--max-nodes=1024"))
            {
                std::cerr << "error: specify one walk limit (256, 512 or 1024)\n";
                return 1;
            }
            nodes_selected = true;
            max_nodes = flag == "--max-nodes=1024" ? 1024u :
                flag == "--max-nodes=512" ? 512u : default_max_nodes;
        }
        else
        {
            break;
        }
    }
    if (outgoing)
    {
        linear = true;
    }
    if (linear)
    {
        structural = true;
    }
    if (structural)
    {
        neighbourhood = true;
    }
    if (neighbourhood)
    {
        iterate = true;
    }
    if (iterate)
    {
        context = addresses = similar = true;
    }
    const auto count = argc - first_image;
    if (count < 2 || count > static_cast<int>(max_images))
    {
        std::cerr << "usage: ee-compare-functions [--context] [--addresses] [--similar] [--iterate] [--neighbourhood] [--structural] [--linear] [--outgoing-observations] [--max-nodes=256|512|1024] <elf> <elf> [elf ...] (2-8 linked images)\n";
        return 1;
    }
    std::vector<s_image> images(static_cast<std::size_t>(count));
    t_groups groups;
    comparison_addresses::t_groups address_groups;
    comparison_addresses::t_strings strings;
    auto input_budget = max_input;
    auto key_budget = max_nodes == default_max_nodes ? max_key_words : 2u * max_key_words;
    for (std::size_t i = 0u; i < images.size(); ++i)
    {
        std::ifstream stream(argv[i + static_cast<std::size_t>(first_image)], std::ios::binary | std::ios::ate);
        const auto length = stream.tellg();
        if (!stream || length < std::streampos{0} ||
            static_cast<std::uint64_t>(static_cast<std::streamoff>(length)) > input_budget)
        {
            std::cerr << "error: input unavailable or exceeds aggregate limit\n";
            return 2;
        }
        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(static_cast<std::streamoff>(length)));
        input_budget -= bytes.size();
        stream.seekg(0);
        if (!stream || (!bytes.empty() && !stream.read(reinterpret_cast<char*>(bytes.data()),
            static_cast<std::streamsize>(bytes.size()))))
        {
            return 2;
        }
        const auto file = elf::c_file::open(bytes);
        if (!file || file->header().kind() != elf::e_file_kind::executable ||
            !collect(*file, i, images[i], groups, key_budget, context || similar,
                addresses ? &address_groups : nullptr, strings, max_nodes))
        {
            std::cerr << "error: unsupported, malformed or excessive discovery input\n";
            return 3;
        }
    }
    std::optional<comparison_similarity::s_report> similarity;
    if (similar)
    {
        similarity = comparison_similarity::observe(groups, images.size(),
            max_nodes == default_max_nodes ? comparison_similarity::max_cells : 4u * comparison_similarity::max_cells);
        if (!similarity)
        {
            std::cerr << "error: similarity work limit exceeded\n";
            return 3;
        }
    }
    std::optional<comparison_iteration::s_report> iteration;
    if (iterate)
    {
        iteration = comparison_iteration::observe(groups, images.size(), address_groups, *similarity);
        if (!iteration)
        {
            std::cerr << "error: iteration work limit exceeded\n";
            return 3;
        }
    }
    std::optional<comparison_neighbourhood::s_report> neighbourhood_report;
    if (neighbourhood)
    {
        neighbourhood_report = comparison_neighbourhood::observe(groups, images.size(), *iteration);
        if (!neighbourhood_report)
        {
            std::cerr << "error: neighbourhood observation limit exceeded\n";
            return 3;
        }
    }
    std::optional<comparison_structural::s_report> structural_report;
    if (structural)
    {
        structural_report = comparison_structural::observe(groups, images.size(), *iteration, *neighbourhood_report,
            max_nodes == default_max_nodes ? comparison_similarity::max_cells : 4u * comparison_similarity::max_cells);
        if (!structural_report)
        {
            std::cerr << "error: structural projection or work limit exceeded\n";
            return 3;
        }
    }
    std::optional<comparison_graph_change::s_report> linear_report;
    if (linear)
    {
        linear_report = comparison_graph_change::observe(groups, images.size(), *iteration, *neighbourhood_report,
            *structural_report, max_nodes == default_max_nodes ? comparison_similarity::max_cells : 4u * comparison_similarity::max_cells);
        if (!linear_report)
        {
            std::cerr << "error: linear projection or work limit exceeded\n";
            return 3;
        }
    }
    std::optional<comparison_outgoing_observer::s_report> outgoing_report;
    if (outgoing)
    {
        outgoing_report = comparison_outgoing_observer::observe(groups, images.size(), *iteration, *neighbourhood_report,
            *structural_report, *linear_report, max_nodes == default_max_nodes ? comparison_similarity::max_cells : 4u * comparison_similarity::max_cells);
        if (!outgoing_report)
        {
            std::cerr << "error: outgoing observation or work limit exceeded\n";
            return 3;
        }
    }
    std::cout.imbue(std::locale::classic());
    write_report(images, groups, context, addresses ? &address_groups : nullptr, strings.size(),
        similarity ? &*similarity : nullptr, max_nodes, iteration ? &*iteration : nullptr,
        neighbourhood_report ? &*neighbourhood_report : nullptr, structural_report ? &*structural_report : nullptr,
        linear_report ? &*linear_report : nullptr, outgoing_report ? &*outgoing_report : nullptr);
    return 0;
}
}

int main(int argc, char** argv)
{
    return ee_reference::cli::complete_stdout(run_cli(argc, argv));
}
