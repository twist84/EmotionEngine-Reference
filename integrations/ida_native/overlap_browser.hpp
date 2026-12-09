#pragma once

#include "replacement_planner.hpp"

namespace ee_ida
{
inline constexpr std::size_t max_overlap_runs = 128;

struct s_overlap_run
{
    s_idb_range linked;
    std::optional<s_idb_range> mapped;
    unsigned selected_role = 0, peer_role = 0;
};

struct s_overlap_peer
{
    std::uint32_t entry = 0;
    std::size_t selected_words = 0, peer_words = 0, common_words = 0;
    std::size_t ordinary_both = 0, delay_both = 0, mixed_roles = 0, mapping_disagreement = 0;
    bool selected_contains_peer_entry = false, peer_contains_selected_entry = false;
    bool peer_incomplete = false;
    std::size_t omitted_runs = 0;
    std::vector<s_overlap_run> runs;
};

struct s_overlap_report
{
    std::size_t unique_common_words = 0, unobserved_peers = 0;
    std::vector<s_overlap_peer> peers;
};

inline unsigned walk_role(const s_walk_member& member)
{
    return (member.ordinary ? 1u : 0u) | (member.delay ? 2u : 0u);
}

inline const char* walk_role_name(unsigned role)
{
    switch (role)
    {
    case 1: return "ordinary";
    case 2: return "delay";
    case 3: return "ordinary+delay";
    default: return "unknown";
    }
}

inline bool incomplete_walk(const s_replacement_range& row)
{
    return row.walk_error.has_value() || row.changed_owner || row.incomplete != 0 ||
        row.indirect_exits != 0 || row.rejected_delays != 0 || row.unverified != 0;
}

// Compare one selected walk against all other observed walks. Do not turn
// a shared PC into an ownership decision or silently ignore unknown peers.
inline std::optional<s_overlap_report> inspect_walk_overlaps(const s_replacement_plan& plan,
    std::size_t selected, std::size_t run_limit = max_overlap_runs)
{
    if (selected >= plan.candidates.size() || plan.candidates.size() > max_plan_candidates)
    {
        return std::nullopt;
    }
    std::size_t total = 0;
    for (const auto& candidate : plan.candidates)
    {
        const auto& observations = candidate.member_observations;
        if (observations.size() != candidate.members.size() ||
            observations.size() > max_plan_rows - total)
        {
            return std::nullopt;
        }
        total += observations.size();
        for (std::size_t i = 0; i < observations.size(); ++i)
        {
            const auto& item = observations[i];
            if (item.pc != candidate.members[i] || (item.pc & 3u) != 0 ||
                (i != 0 && observations[i - 1].pc >= item.pc) || walk_role(item) == 0 ||
                (item.mapped && ((*item.mapped & 3u) != 0 || *item.mapped > UINT64_MAX - 4u)))
            {
                return std::nullopt;
            }
        }
    }
    run_limit = std::min(run_limit, max_overlap_runs);
    s_overlap_report result{};
    const auto& chosen = plan.candidates[selected];
    std::map<std::uint32_t, const s_walk_member*> index;
    for (const auto& member : chosen.member_observations)
    {
        index.emplace(member.pc, &member);
    }
    std::set<std::uint32_t> common;
    std::size_t emitted = 0;
    for (std::size_t i = 0; i < plan.candidates.size(); ++i)
    {
        if (i == selected)
        {
            continue;
        }
        const auto& candidate = plan.candidates[i];
        s_overlap_peer peer{};
        peer.entry = candidate.entry;
        peer.selected_words = chosen.members.size();
        peer.peer_words = candidate.members.size();
        peer.peer_incomplete = incomplete_walk(candidate);
        result.unobserved_peers += peer.peer_incomplete || candidate.members.empty() ? 1u : 0u;
        peer.selected_contains_peer_entry = index.contains(candidate.entry);
        std::optional<s_overlap_run> active;
        const auto flush = [&]()
        {
            if (active)
            {
                if (emitted < run_limit)
                {
                    peer.runs.push_back(*active);
                    ++emitted;
                }
                else
                {
                    ++peer.omitted_runs;
                }
                active.reset();
            }
        };
        for (const auto& member : candidate.member_observations)
        {
            peer.peer_contains_selected_entry |= member.pc == chosen.entry;
            const auto found = index.find(member.pc);
            if (found == index.end())
            {
                continue;
            }
            const auto& left = *found->second;
            common.insert(member.pc);
            ++peer.common_words;
            peer.ordinary_both += left.ordinary && member.ordinary ? 1u : 0u;
            peer.delay_both += left.delay && member.delay ? 1u : 0u;
            peer.mixed_roles += walk_role(left) != walk_role(member) ? 1u : 0u;
            s_overlap_run current{{member.pc, std::uint64_t{member.pc} + 4u}, {},
                walk_role(left), walk_role(member)};
            if (left.mapped && left.mapped == member.mapped)
            {
                current.mapped = s_idb_range{*left.mapped, *left.mapped + 4u};
            }
            else
            {
                ++peer.mapping_disagreement;
            }
            if (active && active->linked.end == current.linked.begin &&
                active->selected_role == current.selected_role && active->peer_role == current.peer_role &&
                ((!active->mapped && !current.mapped) ||
                    (active->mapped && current.mapped && active->mapped->end == current.mapped->begin)))
            {
                active->linked.end = current.linked.end;
                if (active->mapped)
                {
                    active->mapped->end = current.mapped->end;
                }
            }
            else
            {
                flush();
                active = current;
            }
        }
        flush();
        if (peer.common_words != 0 || peer.selected_contains_peer_entry || peer.peer_contains_selected_entry)
        {
            result.peers.push_back(std::move(peer));
        }
    }
    result.unique_common_words = common.size();
    return result;
}
}
