#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <vector>
#include <utility>

namespace ee_reference::analysis
{
enum class e_dependency_scope { closed, open, external };
enum class e_candidate_state { retained, excluded_input, excluded_dependency };
enum class e_dependency_state { no_known_target, unique_known_target, ambiguous_known_targets,
    open_unknown, external_unknown, source_excluded, exhausted_closed };

struct s_dependency_candidate
{
    bool admissible = true; // caller-supplied evidence, not inferred ownership
};

struct s_candidate_dependency
{
    std::size_t source;
    e_dependency_scope scope;
    std::span<const std::size_t> alternatives; // indexes into candidates
};

struct s_candidate_observation
{
    e_candidate_state state = e_candidate_state::retained;
    std::size_t excluding_dependency = static_cast<std::size_t>(-1);
    bool possible_cycle = false;
};

struct s_dependency_observation
{
    e_dependency_state state;
    std::vector<std::size_t> retained_alternatives;
};

struct s_candidate_dependencies
{
    std::vector<s_candidate_observation> candidates;
    std::vector<s_dependency_observation> dependencies;
};

struct s_candidate_dependency_limits
{
    std::size_t candidates = 65536u, dependencies = 262144u, alternatives = 1000000u;
};

enum class e_candidate_dependency_error { invalid_input, work_limit };

// Every closed dependency requires at least one listed alternative. Open
// and external dependencies cannot exclude a source merely for missing
// evidence. Compute the greatest surviving fixed point, not a chosen
// assignment; cycles may survive without independent supporting evidence.
// Duplicate alternatives are malformed. No recursive traversal or partial
// report on limit exhaustion.
inline std::expected<s_candidate_dependencies,e_candidate_dependency_error> observe_candidate_dependencies(
    std::span<const s_dependency_candidate> candidates,
    std::span<const s_candidate_dependency> dependencies,
    s_candidate_dependency_limits limits = {})
{
    using e = e_candidate_dependency_error;
    using state = e_candidate_state;
    using scope = e_dependency_scope;
    using ds = e_dependency_state;
    if (candidates.size() > limits.candidates || dependencies.size() > limits.dependencies)
    {
        return std::unexpected(e::work_limit);
    }
    s_candidate_dependencies result;
    result.candidates.resize(candidates.size());
    std::vector<std::vector<std::size_t>> reverse(candidates.size()), forward(candidates.size());
    std::vector<std::vector<std::size_t>> alternatives;
    std::vector<std::size_t> remaining, queue;
    for (std::size_t i = 0u; i < candidates.size(); ++i)
    {
        if (!candidates[i].admissible)
        {
            result.candidates[i].state = state::excluded_input;
            queue.push_back(i);
        }
    }
    for (std::size_t i = 0u; i < dependencies.size(); ++i)
    {
        const auto& d = dependencies[i];
        if (d.source >= candidates.size() ||
            (d.scope != scope::closed && d.scope != scope::open && d.scope != scope::external) ||
            (d.scope == scope::external && !d.alternatives.empty()))
        {
            return std::unexpected(e::invalid_input);
        }
        if (d.alternatives.size() > limits.alternatives)
        {
            return std::unexpected(e::work_limit);
        }
        limits.alternatives -= d.alternatives.size();
        auto& values = alternatives.emplace_back(d.alternatives.begin(),d.alternatives.end());
        std::sort(values.begin(),values.end());
        if ((!values.empty() && values.back() >= candidates.size()) ||
            std::adjacent_find(values.begin(),values.end()) != values.end())
        {
            return std::unexpected(e::invalid_input);
        }
        remaining.push_back(values.size());
        if (d.scope == scope::closed)
        {
            for (const auto target : values)
            {
                reverse[target].push_back(i);
            }
        }
    }
    const auto exclude = [&](std::size_t i)
    {
        const auto source = dependencies[i].source;
        auto& c = result.candidates[source];
        if (c.state == state::retained)
        {
            c.state = state::excluded_dependency;
            c.excluding_dependency = i;
            queue.push_back(source);
        }
    };
    for (std::size_t i = 0u; i < dependencies.size(); ++i)
    {
        if (dependencies[i].scope == scope::closed && remaining[i] == 0u)
        {
            exclude(i);
        }
    }
    for (std::size_t cursor = 0u; cursor < queue.size(); ++cursor)
    {
        for (const auto i : reverse[queue[cursor]])
        {
            if (--remaining[i] == 0u)
            {
                exclude(i);
            }
        }
    }

    // Retain every surviving alternative and distinguish closed exhaustion
    // from an excluded source whose other dependencies may still have targets.
    // Reuse reverse storage for the surviving candidate graph.
    for (auto& edges : reverse)
    {
        edges.clear();
    }
    for (std::size_t i = 0u; i < dependencies.size(); ++i)
    {
        const auto& d = dependencies[i];
        s_dependency_observation observation{ds::no_known_target,{}};
        const bool live = result.candidates[d.source].state == state::retained;
        for (const auto target : alternatives[i])
        {
            if (result.candidates[target].state == state::retained)
            {
                observation.retained_alternatives.push_back(target);
                if (live)
                {
                    forward[d.source].push_back(target);
                    reverse[target].push_back(d.source);
                }
            }
        }
        if (d.scope == scope::closed && observation.retained_alternatives.empty())
        {
            observation.state = ds::exhausted_closed;
        }
        else if (!live)
        {
            observation.state = ds::source_excluded;
        }
        else if (d.scope == scope::external)
        {
            observation.state = ds::external_unknown;
        }
        else if (d.scope == scope::open)
        {
            observation.state = ds::open_unknown;
        }
        else
        {
            observation.state = observation.retained_alternatives.size() == 1u ?
                ds::unique_known_target : ds::ambiguous_known_targets;
        }
        result.dependencies.push_back(std::move(observation));
    }

    // Iterative two-pass strongly connected components on possible edges.
    // A cycle is possible, not necessarily required by every alternative.
    struct s_frame { std::size_t node, next; };
    std::vector<bool> seen(candidates.size(),false);
    std::vector<std::size_t> order;
    std::vector<s_frame> stack;
    for (std::size_t i = 0u; i < candidates.size(); ++i)
    {
        if (seen[i] || result.candidates[i].state != state::retained)
        {
            continue;
        }
        seen[i] = true;
        stack.push_back({i,0u});
        while (!stack.empty())
        {
            auto& top = stack.back();
            if (top.next < forward[top.node].size())
            {
                const auto target = forward[top.node][top.next++];
                if (!seen[target])
                {
                    seen[target] = true;
                    stack.push_back({target,0u});
                }
            }
            else
            {
                order.push_back(top.node);
                stack.pop_back();
            }
        }
    }
    std::fill(seen.begin(),seen.end(),false);
    std::vector<std::size_t> component;
    for (auto i = order.rbegin(); i != order.rend(); ++i)
    {
        if (seen[*i])
        {
            continue;
        }
        component.clear();
        component.push_back(*i);
        seen[*i] = true;
        for (std::size_t cursor = 0u; cursor < component.size(); ++cursor)
        {
            for (const auto source : reverse[component[cursor]])
            {
                if (!seen[source])
                {
                    seen[source] = true;
                    component.push_back(source);
                }
            }
        }
        const auto& edges = forward[*i];
        const bool cyclic = component.size() > 1u ||
            std::find(edges.begin(),edges.end(),*i) != edges.end();
        for (const auto node : component)
        {
            result.candidates[node].possible_cycle = cyclic;
        }
    }
    return result;
}
}
