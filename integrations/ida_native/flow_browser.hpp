#pragma once

#include "candidate_browser.hpp"
#include <ee_reference/entry_relationships.hpp>

namespace ee_ida
{
inline constexpr std::size_t max_flow_nodes = 256;

struct s_flow_row
{
    s_candidate candidate;
    std::string membership;
    std::string boundary;
    std::string edges;
    std::optional<std::uint32_t> parent;
    bool accepted_delay = false;
    analysis::e_ee_boundary boundary_kind = analysis::e_ee_boundary::missing;
};

struct s_walk_edge
{
    std::uint32_t target = 0;
    analysis::e_ee_edge kind = analysis::e_ee_edge::linear;
    bool executes_delay = false, traversed = false;
    bool operator==(const s_walk_edge&) const = default;
};

struct s_walk_control
{
    std::uint32_t pc = 0;
    std::optional<std::uint32_t> delay;
    bool exact_return = false;
    std::vector<s_walk_edge> successors;
    bool operator==(const s_walk_control&) const = default;
};

struct s_flow_report
{
    std::vector<s_flow_row> rows;
    std::optional<analysis::s_entry_walk> relationship;
    std::vector<analysis::s_entry_relation> related_entries;
    std::optional<analysis::e_discovery_error> relationship_error;
    bool relationships_requested = false;
    std::size_t relationship_unobserved = 0;
    std::size_t ordinary = 0, delays = 0;
    std::vector<s_walk_control> control;
};

inline const char* boundary_name(analysis::e_ee_boundary value)
{
    using enum analysis::e_ee_boundary;
    switch (value)
    {
    case linear: return "linear";
    case transfer: return "transfer";
    case indirect: return "indirect";
    case stop: return "stop";
    case missing: return "missing";
    case missing_delay: return "missing delay";
    case complex_delay: return "complex delay";
    }
    return "unknown";
}

inline const char* edge_name(analysis::e_ee_edge value)
{
    using enum analysis::e_ee_edge;
    switch (value)
    {
    case linear: return "linear";
    case taken: return "taken";
    case not_taken: return "not taken";
    case call_target: return "call target";
    case call_return_candidate: return "possible return";
    }
    return "unknown";
}

inline s_candidate flow_word(const ee::elf::c_file& file, std::uint32_t pc,
    std::optional<std::uint32_t> word)
{
    s_candidate result{};
    result.evidence.address = pc;
    result.evidence.first_word = word;
    if (word)
    {
        const auto mapping = analysis::map_executable(file, pc, 4);
        if (mapping)
        {
            result.evidence.file_offset = mapping->file_offset;
            result.evidence.program = mapping->program_index;
        }
        const auto decoded = ee::decode_ee(*word);
        result.instruction = ee::disassemble(decoded, {pc}).text;
        result.selector = ee::selector_status_name(decoded.status);
    }
    return result;
}

inline std::expected<s_flow_report, analysis::e_ee_flow_error> inspect_candidate(
    const ee::elf::c_file& file, std::uint32_t entry, const s_scan& scan,
    bool include_relationships, std::size_t max_nodes = max_flow_nodes,
    std::size_t mapping_budget = 16000000)
{
    using namespace analysis;
    constexpr auto policy = e_ee_flow_policy::intraprocedural_candidates;
    if (!map_executable(file, entry, 4))
    {
        return std::unexpected(e_ee_flow_error::invalid_entry);
    }
    if (max_nodes > max_flow_nodes)
    {
        return std::unexpected(e_ee_flow_error::node_limit);
    }
    // Account for the extra per-row file mappings in addition to the
    // library's bounded walk. Refuse before building a partial report.
    const auto cost = std::size_t{file.header().phnum};
    const auto reserve = 2u * max_nodes * cost;
    if (mapping_budget < reserve)
    {
        return std::unexpected(e_ee_flow_error::mapping_limit);
    }
    const auto flow = inspect_ee_elf_flow(file, entry, {}, max_nodes,
        mapping_budget - reserve, policy);
    if (!flow)
    {
        return std::unexpected(flow.error());
    }
    s_flow_report result{};
    result.relationships_requested = include_relationships;
    std::set<std::uint32_t> delay_pcs;
    for (const auto& node : flow->nodes)
    {
        s_walk_control control{};
        control.pc = node.pc;
        control.exact_return = node.boundary == e_ee_boundary::indirect &&
            node.word == 0x03e00008u;
        std::string edges;
        for (const auto& edge : node.successors)
        {
            if (!edges.empty())
            {
                edges += "; ";
            }
            control.successors.push_back({edge.target, edge.kind, edge.executes_delay,
                traversed_ee_edge(edge.kind, policy)});
            edges += edge_name(edge.kind);
            edges += " " + ee::hex_word(edge.target);
            edges += traversed_ee_edge(edge.kind, policy) ? " [walk]" : " [not walked]";
            edges += edge.executes_delay ? " [delay]" : " [no delay]";
        }
        if (node.indirect_candidate)
        {
            if (!edges.empty())
            {
                edges += "; ";
            }
            edges += "indirect hint " + ee::hex_word(*node.indirect_candidate);
            edges += node.indirect_executable_mapping.value_or(false)
                ? " [mapped, not walked]" : " [unverified, not walked]";
        }
        result.rows.push_back({flow_word(file, node.pc, node.word), "ordinary",
            boundary_name(node.boundary), std::move(edges), {}, false, node.boundary});
        result.ordinary += node.word.has_value() ? 1u : 0u;
        if (node.delay_pc)
        {
            const bool accepted = node.delay_word.has_value() &&
                (node.boundary == e_ee_boundary::transfer || node.boundary == e_ee_boundary::indirect);
            if (accepted)
            {
                delay_pcs.insert(*node.delay_pc);
                control.delay = node.delay_pc;
            }
            result.rows.push_back({flow_word(file, *node.delay_pc, node.delay_word),
                accepted ? "delay" : "delay observation", boundary_name(node.boundary),
                {}, node.pc, accepted, node.boundary});
        }
        result.control.push_back(std::move(control));
    }
    std::sort(result.control.begin(), result.control.end(),
        [](const auto& a, const auto& b) { return a.pc < b.pc; });
    result.delays = delay_pcs.size();
    if (include_relationships)
    {
        s_entry_audit audit{};
        audit.records.reserve(scan.rows.size());
        for (const auto& row : scan.rows)
        {
            audit.records.push_back(row.evidence);
        }
        const auto relationships = inspect_entry_relationships(file, audit,
            max_nodes, mapping_budget);
        if (relationships)
        {
            for (const auto& walk : relationships->walks)
            {
                if (walk.node_limited || walk.ordinary == 0)
                {
                    ++result.relationship_unobserved;
                }
            }
            for (const auto& walk : relationships->walks)
            {
                if (walk.entry == entry)
                {
                    result.relationship = walk;
                    break;
                }
            }
            for (const auto& relation : relationships->relations)
            {
                if (relation.from == entry || relation.to == entry)
                {
                    result.related_entries.push_back(relation);
                }
            }
        }
        else
        {
            result.relationship_error = relationships.error();
        }
    }
    return result;
}
}
