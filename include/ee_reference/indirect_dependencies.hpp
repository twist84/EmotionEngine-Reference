#pragma once

#include <ee_reference/candidate_dependencies.hpp>
#include <ee_reference/indirect_provenance.hpp>

#include <functional>

namespace ee_reference::analysis
{
struct s_indirect_candidate_input
{
    std::uint64_t image; // caller-established coordinate identity
    std::reference_wrapper<const s_indirect_provenance> provenance;
    bool admissible = true;
};

struct s_indirect_dependency_alternative
{
    std::size_t candidate;
    bool constant, receiver;
};

struct s_indirect_dependency_evidence
{
    std::size_t source, site; // input candidate and its indirect site index
    std::vector<s_indirect_dependency_alternative> alternatives;
};

struct s_indirect_dependencies
{
    std::vector<s_indirect_dependency_evidence> evidence;
    s_candidate_dependencies graph;
};

// Correlate only exact mapped target addresses to supplied candidate
// entry addresses in the same caller-established image. The list remains
// open even if every known alternative is excluded or no match exists.
// Preserve aliases, contexts and the two independent evidence categories;
// never select a receiver type, establish ownership or invent completeness.
inline std::expected<s_indirect_dependencies,e_candidate_dependency_error>
observe_indirect_dependencies(std::span<const s_indirect_candidate_input> inputs,
    s_candidate_dependency_limits limits = {})
{
    using e = e_candidate_dependency_error;
    if (inputs.size() > limits.candidates)
    {
        return std::unexpected(e::work_limit);
    }
    using t_key = std::pair<std::uint64_t,std::uint32_t>;
    std::map<t_key,std::vector<std::size_t>> entries;
    std::vector<s_dependency_candidate> candidates;
    for (std::size_t i = 0u; i < inputs.size(); ++i)
    {
        const auto& input = inputs[i];
        const auto entry = input.provenance.get().linked.flow.graph.entry;
        entries[{input.image,entry}].push_back(i);
        candidates.push_back({input.admissible});
    }
    s_indirect_dependencies result;
    std::vector<std::vector<std::size_t>> targets;
    auto remaining = limits.alternatives;
    const auto mapped = [](const std::optional<s_indirect_mapped_word>& row)
    {
        return row && row->word && row->program && row->file_offset && !row->error;
    };
    for (std::size_t source = 0u; source < inputs.size(); ++source)
    {
        const auto& input = inputs[source];
        const auto& sites = input.provenance.get().sites;
        if (sites.size() > limits.dependencies - result.evidence.size())
        {
            return std::unexpected(e::work_limit);
        }
        for (std::size_t i = 0u; i < sites.size(); ++i)
        {
            const auto& site = sites[i];
            std::map<std::size_t,s_indirect_dependency_alternative> alternatives;
            const auto add = [&](const s_indirect_mapped_word& target,bool constant)
            {
                const auto found = entries.find({input.image,target.address});
                if (found == entries.end())
                {
                    return true;
                }
                // Charge every visited alternative even if both categories
                // corroborate the same candidate. Retained output is bounded.
                if (found->second.size() > remaining)
                {
                    return false;
                }
                remaining -= found->second.size();
                for (const auto index : found->second)
                {
                    auto& item = alternatives.try_emplace(index,
                        s_indirect_dependency_alternative{index,false,false}).first->second;
                    if (constant)
                    {
                        item.constant = true;
                    }
                    else
                    {
                        item.receiver = true;
                    }
                }
                return true;
            };
            if (site.usable)
            {
                if (mapped(site.constant_target) && !add(*site.constant_target,true))
                {
                    return std::unexpected(e::work_limit);
                }
                if (site.receiver && mapped(site.receiver->target) &&
                    !add(*site.receiver->target,false))
                {
                    return std::unexpected(e::work_limit);
                }
            }
            auto& evidence = result.evidence.emplace_back(s_indirect_dependency_evidence{source,i,{}});
            auto& target_list = targets.emplace_back();
            for (const auto& [index,item] : alternatives)
            {
                target_list.push_back(index);
                evidence.alternatives.push_back(item);
            }
        }
    }
    std::vector<s_candidate_dependency> dependencies;
    for (std::size_t i = 0u; i < result.evidence.size(); ++i)
    {
        dependencies.push_back({result.evidence[i].source,e_dependency_scope::open,targets[i]});
    }
    auto graph = observe_candidate_dependencies(candidates,dependencies,limits);
    if (!graph)
    {
        return std::unexpected(graph.error());
    }
    result.graph = std::move(*graph);
    return result;
}
}
