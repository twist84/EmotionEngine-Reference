#pragma once

#include <array>
#include <cstddef>
#include <expected>
#include <span>
#include <vector>

namespace ee_reference::analysis
{
// Caller-normalized instruction/edge coordinates. A node is an observation
// point before its outgoing effects. The selected edge alone establishes
// the caller's predicate; preserves_index includes any executed delay slot.
struct s_guard_node
{
    bool open_successors = false;
};

struct s_guard_edge
{
    std::size_t source, target;
    bool preserves_index = false;
};

enum class e_guard_path_status { unreachable, bypass, open, guarded };
enum class e_guard_path_error { invalid_input, work_limit };

struct s_guard_path_result
{
    e_guard_path_status status;
    bool guarded_visit, unguarded_visit, reachable_open;
};

// Two-state reachability on the supplied graph, not a decoded predicate,
// proof of complete CFG, bound, runtime identity or full GPR equivalence.
// Unknown effects must clear preserves_index; unknown successors must be
// open. A consumer revisit after a clobber is also an unguarded visit.
// Parallel edges are distinct (e.g. taken/not-taken with the same target).
inline std::expected<s_guard_path_result,e_guard_path_error> inspect_guard_paths(
    std::span<const s_guard_node> nodes,std::span<const s_guard_edge> edges,
    std::size_t entry,std::size_t consumer,std::size_t guard_edge)
{
    using e = e_guard_path_error;
    using status = e_guard_path_status;
    if (nodes.size()>4096u || edges.size()>16384u)
    {
        return std::unexpected(e::work_limit);
    }
    if (entry>=nodes.size() || consumer>=nodes.size() || guard_edge>=edges.size())
    {
        return std::unexpected(e::invalid_input);
    }
    std::vector<std::vector<std::size_t>> outgoing(nodes.size());
    for (std::size_t i=0u;i<edges.size();++i)
    {
        const auto& edge=edges[i];
        if (edge.source>=nodes.size() || edge.target>=nodes.size())
        {
            return std::unexpected(e::invalid_input);
        }
        outgoing[edge.source].push_back(i);
    }
    std::vector<std::array<bool,2>> visited(nodes.size());
    struct s_visit
    {
        std::size_t node;
        bool guarded;
    };
    std::vector<s_visit> queue{{entry,false}};
    visited[entry][0]=true;
    bool open=false;
    for (std::size_t cursor=0u;cursor<queue.size();++cursor)
    {
        const auto current=queue[cursor];
        open=open || nodes[current.node].open_successors;
        for (const auto i:outgoing[current.node])
        {
            const auto& edge=edges[i];
            const bool guarded=(current.guarded || i==guard_edge) && edge.preserves_index;
            const auto state=guarded?1u:0u;
            if (!visited[edge.target][state])
            {
                visited[edge.target][state]=true;
                queue.push_back({edge.target,guarded});
            }
        }
    }
    const bool clean=visited[consumer][1], dirty=visited[consumer][0];
    const auto result=dirty?status::bypass:open?status::open:
        clean?status::guarded:status::unreachable;
    return s_guard_path_result{result,clean,dirty,open};
}
}
