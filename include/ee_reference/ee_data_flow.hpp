#pragma once

#include <ee_reference/ee_flow.hpp>
#include <ee_reference/primary_constraints.hpp>

#include <deque>

namespace ee_reference::analysis
{
// Values are low words on the modeled graph, not full GPR values or
// proofs of reachability. A missing origin can denote a seed or a join
// of equal values with different defining PCs.
struct s_ee_data_flow_node
{
    std::optional<t_address_constants> incoming;
    std::optional<s_address_hint> address, delay_address;
};

struct s_ee_data_flow
{
    s_ee_flow graph;
    std::vector<s_ee_data_flow_node> nodes; // same indexes as graph.nodes
    std::size_t work = 0;
};

enum class e_ee_data_flow_error { invalid_entry, node_limit, work_limit };

namespace detail
{
inline t_address_constants unknown_address_constants()
{
    return c_address_block{}.constants();
}

inline bool merge_address_constants(std::optional<t_address_constants>& destination,
    const t_address_constants& source)
{
    if (!destination)
    {
        destination = source;
        return true;
    }
    bool changed = false;
    for (std::size_t i = 1; i < source.size(); ++i)
    {
        auto& old = (*destination)[i];
        const auto& next = source[i];
        if (!old)
        {
            continue;
        }
        if (!next || old->low_word != next->low_word)
        {
            old.reset();
            changed = true;
        }
        else if (old->origin && old->origin != next->origin)
        {
            old->origin.reset();
            changed = true;
        }
    }
    return changed;
}

inline bool data_flow_word_supported(std::uint32_t word)
{
    const auto decoded = decode_ee(word);
    return decoded.status == e_selector_status::recognized && decoded.instruction &&
        specified_encoding_fields(*decoded.instruction, word) == e_spec_constraint::matches;
}

inline std::optional<s_address_hint> data_flow_step(t_address_constants& state,
    std::uint32_t word, std::uint32_t pc)
{
    auto block = c_address_block::from_constants(state);
    std::optional<s_address_hint> address;
    const bool supported = data_flow_word_supported(word);
    if (supported)
    {
        address = block.step(word, pc);
    }
    if (!supported || block.stopped())
    {
        state = unknown_address_constants();
    }
    else
    {
        state = block.constants();
    }
    return address;
}
}

// Construct the existing bounded intraprocedural candidate graph, then
// iterate a finite flat low-word lattice to a fixed point. Do not prune
// branch outcomes or assume that a provisional call continuation executes.
// Reader must supply stable, already mapped instruction words; unresolved
// relocation fields must not be supplied as linked instruction evidence.
// No full-register, memory, exception, liveness or ownership analysis.
template<typename t_reader>
inline std::expected<s_ee_data_flow, e_ee_data_flow_error> inspect_ee_data_flow(
    std::uint32_t entry, t_reader read, std::optional<std::uint32_t> gp = {},
    std::size_t max_nodes = 4096, std::size_t max_work = 65536)
{
    using e = e_ee_data_flow_error;
    constexpr auto policy = e_ee_flow_policy::intraprocedural_candidates;
    auto graph = inspect_ee_flow(entry, read, gp, max_nodes, policy);
    if (!graph)
    {
        return std::unexpected(graph.error() == e_ee_flow_error::invalid_entry ?
            e::invalid_entry : e::node_limit);
    }
    s_ee_data_flow result{std::move(*graph), {}, 0};
    const auto count = result.graph.nodes.size();
    if (count > max_work)
    {
        return std::unexpected(e::work_limit);
    }
    result.nodes.resize(count);
    std::map<std::uint32_t, std::size_t> indices;
    for (std::size_t i = 0; i < count; ++i)
    {
        indices.emplace(result.graph.nodes[i].pc, i);
    }
    std::deque<std::size_t> pending{0};
    std::vector<bool> queued(count, false);
    queued[0] = true;
    result.nodes[0].incoming = c_address_block(gp).constants();
    for (; !pending.empty();)
    {
        // Reserve one final observation visit per node. Each iteration
        // visits at most three existing edges and 32 register slots.
        if (result.work >= max_work - count)
        {
            return std::unexpected(e::work_limit);
        }
        ++result.work;
        const auto i = pending.front();
        pending.pop_front();
        queued[i] = false;
        const auto& node = result.graph.nodes[i];
        const auto incoming = *result.nodes[i].incoming;
        for (const auto& edge : node.successors)
        {
            if (!traversed_ee_edge(edge.kind, policy))
            {
                continue;
            }
            auto state = incoming;
            if (edge.kind == e_ee_edge::call_return_candidate)
            {
                // No assumed callee-saved GPR or link value.
                state = detail::unknown_address_constants();
            }
            else if (node.boundary == e_ee_boundary::linear)
            {
                detail::data_flow_step(state, *node.word, node.pc);
            }
            else
            {
                // Conservative for conditional links and any unreviewed
                // control word. A nonlink branch itself writes no GPR.
                if (node.transfer.link || !detail::data_flow_word_supported(*node.word))
                {
                    state = detail::unknown_address_constants();
                }
                if (edge.executes_delay)
                {
                    detail::data_flow_step(state, *node.delay_word, *node.delay_pc);
                }
            }
            const auto next = indices.at(edge.target);
            if (detail::merge_address_constants(result.nodes[next].incoming, state) && !queued[next])
            {
                queued[next] = true;
                pending.push_back(next);
            }
        }
    }
    // Publish observations only from converged inputs, never intermediate
    // states. A delay hint is conditional on executing that slot.
    for (std::size_t i = 0; i < count; ++i)
    {
        ++result.work;
        const auto& node = result.graph.nodes[i];
        auto& row = result.nodes[i];
        if (!row.incoming)
        {
            continue;
        }
        auto state = *row.incoming;
        if (node.boundary == e_ee_boundary::linear)
        {
            row.address = detail::data_flow_step(state, *node.word, node.pc);
        }
        else if ((node.boundary == e_ee_boundary::transfer || node.boundary == e_ee_boundary::indirect) &&
            !node.transfer.link && detail::data_flow_word_supported(*node.word))
        {
            row.delay_address = detail::data_flow_step(state, *node.delay_word, *node.delay_pc);
        }
    }
    return result;
}
}
