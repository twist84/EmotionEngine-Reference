#pragma once

#include <ee_reference/ee_linked_data_flow.hpp>
#include <ee_reference/object_dispatch.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace ee_reference::analysis
{
struct s_indirect_mapped_word
{
    std::uint32_t address;
    std::optional<std::uint32_t> word;
    std::optional<std::size_t> program;
    std::optional<std::uint64_t> file_offset;
    std::optional<e_mapping_error> error;
};

struct s_receiver_provenance
{
    s_object_dispatch shape;
    std::optional<s_constant> root;
    // File-image projections only. A stored object field can change,
    // and a linked low-word address is not a runtime object identity.
    std::optional<s_indirect_mapped_word> receiver_slot, method_slot, target;
};

struct s_indirect_provenance_site
{
    std::uint32_t pc, word;
    unsigned source_register;
    bool link, usable;
    e_ee_boundary boundary;
    std::optional<s_constant> constant;
    std::optional<s_indirect_mapped_word> constant_target;
    std::optional<s_receiver_provenance> receiver;
};

struct s_indirect_provenance
{
    s_ee_linked_data_flow linked;
    std::vector<s_indirect_provenance_site> sites;
    std::size_t additional_mapping_work = 0u;
};

struct s_indirect_provenance_limits
{
    std::size_t nodes = 4096u, work = 65536u, mapping_work = 16000000u,
        sites = 4096u;
};

enum class e_indirect_provenance_error
{
    unsupported_file, invalid_entry, unmapped_entry, node_limit,
    work_limit, mapping_limit, site_limit
};

// Read only an exact linked ELF. Reuse converged low-word facts before
// the transfer (not its delay slot). The optional receiver slice is
// restricted to a unique ordinary predecessor chain in this candidate
// graph; it is NOT proof of dominance outside that graph, or memory state.
inline std::expected<s_indirect_provenance,e_indirect_provenance_error>
inspect_indirect_provenance(const elf::c_file& file,std::uint32_t entry,
    std::optional<std::uint32_t> gp = {},s_indirect_provenance_limits limits = {})
{
    using e = e_indirect_provenance_error;
    auto linked = inspect_ee_linked_data_flow(file,entry,gp,limits.nodes,limits.work,limits.mapping_work);
    if (!linked)
    {
        switch (linked.error())
        {
        case e_ee_linked_data_flow_error::unsupported_file: return std::unexpected(e::unsupported_file);
        case e_ee_linked_data_flow_error::invalid_entry: return std::unexpected(e::invalid_entry);
        case e_ee_linked_data_flow_error::unmapped_entry: return std::unexpected(e::unmapped_entry);
        case e_ee_linked_data_flow_error::node_limit: return std::unexpected(e::node_limit);
        case e_ee_linked_data_flow_error::work_limit: return std::unexpected(e::work_limit);
        case e_ee_linked_data_flow_error::mapping_limit: return std::unexpected(e::mapping_limit);
        }
        return std::unexpected(e::work_limit);
    }
    s_indirect_provenance result{std::move(*linked),{},0u};
    auto budget = limits.mapping_work - result.linked.mapping_work;
    const auto cost = std::size_t{file.header().phnum};
    const auto map = [&](std::uint32_t address,bool executable)
        -> std::expected<s_indirect_mapped_word,e>
    {
        if (cost > budget)
        {
            return std::unexpected(e::mapping_limit);
        }
        budget -= cost;
        result.additional_mapping_work += cost;
        const auto mapped = map_linked_words(file,address,4u,executable);
        s_indirect_mapped_word row{address,{},{},{},{}};
        if (mapped)
        {
            row.word = elf::detail::u32(mapped->bytes,0u);
            row.program = mapped->program_index;
            row.file_offset = mapped->file_offset;
        }
        else
        {
            row.error = mapped.error();
        }
        return row;
    };
    const auto& graph = result.linked.flow.graph;
    const auto& facts = result.linked.flow.nodes;
    struct s_predecessor
    {
        std::size_t count = 0u, index = 0u;
        bool linear = false;
    };
    std::map<std::uint32_t,std::size_t> indices;
    std::vector<s_predecessor> predecessors(graph.nodes.size());
    for (std::size_t i = 0u; i < graph.nodes.size(); ++i)
    {
        indices.emplace(graph.nodes[i].pc,i);
    }
    for (std::size_t i = 0u; i < graph.nodes.size(); ++i)
    {
        for (const auto& edge : graph.nodes[i].successors)
        {
            if (!traversed_ee_edge(edge.kind,e_ee_flow_policy::intraprocedural_candidates))
            {
                continue;
            }
            auto& predecessor = predecessors[indices.at(edge.target)];
            ++predecessor.count;
            predecessor.index = i;
            predecessor.linear = edge.kind == e_ee_edge::linear;
        }
    }
    for (std::size_t i = 0u; i < graph.nodes.size(); ++i)
    {
        const auto& node = graph.nodes[i];
        if (node.transfer.kind != e_ee_transfer::indirect || !node.word || !node.transfer.source_register)
        {
            continue;
        }
        if (result.sites.size() >= limits.sites)
        {
            return std::unexpected(e::site_limit);
        }
        const auto source = *node.transfer.source_register;
        const auto aliased_link = node.transfer.link && ((*node.word >> 11u) & 31u) == source;
        const bool usable = node.boundary == e_ee_boundary::indirect && !aliased_link &&
            facts[i].incoming.has_value() && detail::data_flow_word_supported(*node.word) &&
            detail::data_flow_word_supported(*node.delay_word);
        s_indirect_provenance_site site{node.pc,*node.word,source,node.transfer.link,
            usable,node.boundary,{},{},{}};
        if (!usable)
        {
            result.sites.push_back(std::move(site));
            continue;
        }
        site.constant = (*facts[i].incoming)[source];
        if (site.constant)
        {
            auto target = map(site.constant->low_word,true);
            if (!target)
            {
                return std::unexpected(target.error());
            }
            site.constant_target = std::move(*target);
        }

        // At most sixteen preceding words, plus transfer and delay.
        // Stop at graph entry, joins, nonordinary edges, or address wrap.
        std::vector<std::size_t> chain{i};
        auto current = i;
        for (; chain.size() <= 16u && current != 0u;)
        {
            const auto& previous = predecessors[current];
            const auto& prior = graph.nodes[previous.index];
            if (previous.count != 1u || !previous.linear || !prior.word ||
                std::uint64_t{prior.pc} + 4u != graph.nodes[current].pc)
            {
                break;
            }
            chain.push_back(previous.index);
            current = previous.index;
        }
        if (chain.size() >= 3u && std::uint64_t{node.pc} + 8u <= 0x100000000ULL)
        {
            std::reverse(chain.begin(),chain.end());
            std::array<std::uint8_t,72> bytes{};
            std::size_t n = 0u;
            const auto append = [&](std::uint32_t word)
            {
                for (unsigned b = 0u; b < 4u; ++b)
                {
                    bytes[n++] = static_cast<std::uint8_t>(word >> (8u*b));
                }
            };
            bool supported = true;
            for (const auto index : chain)
            {
                const auto word = *graph.nodes[index].word;
                supported = supported && detail::data_flow_word_supported(word);
                append(word);
            }
            append(*node.delay_word);
            auto shape = supported ? inspect_object_dispatch(std::span(bytes).first(n),
                graph.nodes[chain.front()].pc,chain.size()-1u) : std::nullopt;
            if (shape)
            {
                s_receiver_provenance receiver{std::move(*shape),{},{},{},{}};
                const auto first_load = std::find_if(receiver.shape.dependencies.begin(),
                    receiver.shape.dependencies.end(),[](const auto& d){ return d.load; });
                const auto last_load = std::find_if(receiver.shape.dependencies.rbegin(),
                    receiver.shape.dependencies.rend(),[](const auto& d){ return d.load; });
                if (first_load != receiver.shape.dependencies.end() &&
                    last_load != receiver.shape.dependencies.rend())
                {
                    const auto& incoming = facts[indices.at(first_load->pc)].incoming;
                    if (incoming)
                    {
                        receiver.root = (*incoming)[receiver.shape.root_register];
                    }
                    if (receiver.root)
                    {
                        const auto address = receiver.root->low_word +
                            static_cast<std::uint32_t>(first_load->offset);
                        auto field = map(address,false);
                        if (!field)
                        {
                            return std::unexpected(field.error());
                        }
                        receiver.receiver_slot = std::move(*field);
                        if (receiver.receiver_slot->word)
                        {
                            const auto slot = *receiver.receiver_slot->word +
                                static_cast<std::uint32_t>(last_load->offset);
                            auto method = map(slot,false);
                            if (!method)
                            {
                                return std::unexpected(method.error());
                            }
                            receiver.method_slot = std::move(*method);
                            if (receiver.method_slot->word)
                            {
                                auto target = map(*receiver.method_slot->word,true);
                                if (!target)
                                {
                                    return std::unexpected(target.error());
                                }
                                receiver.target = std::move(*target);
                            }
                        }
                    }
                }
                site.receiver = std::move(receiver);
            }
        }
        result.sites.push_back(std::move(site));
    }
    return result;
}
}
