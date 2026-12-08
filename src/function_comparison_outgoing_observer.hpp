#pragma once

#include "function_comparison_graph_change.hpp"
#include "function_comparison_outgoing.hpp"

namespace comparison_outgoing_observer
{
struct s_match
{
    comparison_structural::s_match body;
    comparison_outgoing::t_sequence calls;
    std::size_t distinct_anchors;
};
struct s_report
{
    std::size_t observations = 0u, topology_words = 0u, call_slots = 0u, call_keys = 0u, cells = 0u;
    std::size_t parents = 0u, ambiguous = 0u, missing = 0u, unresolved = 0u, no_calls = 0u, resolved = 0u;
    std::size_t children = 0u, unique = 0u, filtered = 0u, unchanged = 0u, compared = 0u, rejected = 0u;
    std::vector<s_match> candidates;
};

template<typename t_groups>
std::optional<s_report> observe(const t_groups& groups, std::size_t image_count,
    const comparison_iteration::s_report& iteration, const comparison_neighbourhood::s_report& neighbourhood,
    const comparison_structural::s_report& structural, const comparison_graph_change::s_report& linear,
    std::size_t cell_limit, comparison_outgoing::s_budget limits = {},
    std::size_t topology_limit = comparison_structural::max_key_words)
{
    if (image_count < 2u || image_count > 8u)
    {
        return {};
    }
    const auto anchors = comparison_context::observe_anchors(groups, image_count);
    auto reserved = iteration.reserved;
    const auto reserve = [&](const auto& matches)
    {
        for (const auto& match : matches)
        {
            for (const auto& member : match.members)
            {
                reserved.emplace(member.image, member.entry);
            }
        }
    };
    reserve(neighbourhood.complete);
    reserve(neighbourhood.partial);
    reserve(structural.matches);
    reserve(linear.matches);
    std::array<std::map<std::uint32_t, std::size_t>, 8> positions;
    for (const auto& [coordinate, id] : anchors.groups)
    {
        positions[coordinate.first].emplace(coordinate.second, id);
    }
    struct s_item
    {
        comparison_structural::s_member member;
        comparison_outgoing::s_member outgoing;
        const comparison_similarity::t_words* raw;
        bool pointer_only;
    };
    using t_key = std::pair<std::pair<std::size_t, std::size_t>, comparison_structure::t_key>;
    std::map<t_key, std::vector<s_item>> partitions;
    s_report report;
    auto budget = limits;
    std::size_t group_index = 0u;
    for (const auto& [shape, group] : groups)
    {
        const auto topology = comparison_structure::project(shape);
        if (!topology)
        {
            return {};
        }
        for (const auto& [raw, members] : group.exact)
        {
            for (const auto& member : members)
            {
                if (report.observations == limits.observations || member.calls.size() > limits.slots - report.call_slots)
                {
                    return {};
                }
                ++report.observations;
                report.call_slots += member.calls.size();
                const auto& image = positions[member.image];
                const auto right = image.lower_bound(member.entry);
                if (right == image.begin() || right == image.end() || right->first == member.entry)
                {
                    continue;
                }
                const auto left = std::prev(right);
                if (topology->size() > topology_limit - report.topology_words)
                {
                    return {};
                }
                report.topology_words += topology->size();
                partitions[{{left->second, right->second}, *topology}].push_back({
                    {member.image, group_index, 0u, member.entry, member.entry - left->first, right->first - member.entry},
                    {member.image, member.calls}, &raw, member.pointer_only});
            }
        }
        ++group_index;
    }
    auto remaining = cell_limit;
    for (const auto& [key, items] : partitions)
    {
        ++report.parents;
        std::vector<comparison_outgoing::s_member> outgoing;
        for (const auto& item : items)
        {
            outgoing.push_back(item.outgoing);
        }
        const auto partition = comparison_outgoing::partition(outgoing, image_count, anchors.groups, budget);
        if (!partition)
        {
            return {};
        }
        using comparison_outgoing::e_status;
        switch (partition->status)
        {
        case e_status::unambiguous:
            continue;
        case e_status::missing_image:
            ++report.ambiguous;
            ++report.missing;
            continue;
        case e_status::unresolved:
            ++report.ambiguous;
            ++report.unresolved;
            continue;
        case e_status::no_calls:
            ++report.ambiguous;
            ++report.no_calls;
            continue;
        case e_status::resolved:
            ++report.ambiguous;
            ++report.resolved;
            break;
        }
        for (const auto& [calls, indices] : partition->children)
        {
            ++report.children;
            if (!comparison_outgoing::full_unique(indices, outgoing, image_count))
            {
                continue;
            }
            ++report.unique;
            bool valid = true, changed = false;
            comparison_structural::s_match match{key.first.first, key.first.second, 100u, {}};
            std::vector<comparison_similarity::t_words> words;
            for (const auto index : indices)
            {
                const auto& item = items[index];
                auto member = item.member;
                words.push_back(comparison_similarity::comparison_words(*item.raw));
                member.words = words.back().size();
                valid = valid && !item.pointer_only && member.before <= comparison_neighbourhood::max_distance &&
                    member.after <= comparison_neighbourhood::max_distance && member.words >= comparison_similarity::min_words &&
                    !reserved.contains({member.image, member.entry});
                changed = changed || member.group != items[indices.front()].member.group;
                match.members.push_back(member);
            }
            if (!valid)
            {
                ++report.filtered;
                continue;
            }
            if (!changed)
            {
                ++report.unchanged;
                continue;
            }
            ++report.compared;
            for (std::size_t i = 0u; i < words.size() && valid; ++i)
            {
                for (std::size_t j = i + 1u; j < words.size() && valid; ++j)
                {
                    const auto longest = std::max(words[i].size(), words[j].size());
                    if (100u * std::min(words[i].size(), words[j].size()) < comparison_similarity::min_percent * longest)
                    {
                        valid = false;
                        break;
                    }
                    const auto common = comparison_similarity::common_words(words[i], words[j], remaining);
                    if (!common)
                    {
                        return {};
                    }
                    const auto percent = 100u * *common / longest;
                    valid = *common >= comparison_similarity::min_words && percent >= comparison_similarity::min_percent;
                    match.minimum_percent = std::min(match.minimum_percent, percent);
                }
            }
            if (valid)
            {
                const std::set<std::size_t> distinct(calls.begin(), calls.end());
                report.candidates.push_back({std::move(match), calls, distinct.size()});
            }
            else
            {
                ++report.rejected;
            }
        }
    }
    report.call_keys = limits.keys - budget.keys;
    report.cells = cell_limit - remaining;
    return report;
}

inline void write(std::ostream& out, const s_report& report)
{
    out << ",\"outgoing_observations\":{\"observations\":" << report.observations
        << ",\"topology_words\":" << report.topology_words << ",\"call_slots\":" << report.call_slots
        << ",\"call_keys\":" << report.call_keys << ",\"cells\":" << report.cells
        << ",\"parents\":" << report.parents << ",\"ambiguous\":" << report.ambiguous << ",\"missing\":" << report.missing
        << ",\"unresolved\":" << report.unresolved << ",\"no_calls\":" << report.no_calls << ",\"resolved\":" << report.resolved
        << ",\"children\":" << report.children << ",\"unique\":" << report.unique << ",\"filtered\":" << report.filtered
        << ",\"unchanged\":" << report.unchanged << ",\"compared\":" << report.compared << ",\"rejected\":" << report.rejected
        << ",\"candidates\":[";
    bool first = true;
    for (const auto& candidate : report.candidates)
    {
        const auto& match = candidate.body;
        out << (first ? "" : ",") << "{\"left_anchor\":" << match.left_anchor << ",\"right_anchor\":" << match.right_anchor
            << ",\"minimum_percent\":" << match.minimum_percent << ",\"distinct_anchors\":" << candidate.distinct_anchors
            << ",\"calls\":[";
        first = false;
        for (std::size_t i = 0u; i < candidate.calls.size(); ++i)
        {
            out << (i ? "," : "") << candidate.calls[i];
        }
        out << "],\"members\":[";
        bool first_member = true;
        for (const auto& member : match.members)
        {
            out << (first_member ? "" : ",") << "{\"image\":" << member.image << ",\"entry\":" << member.entry
                << ",\"group\":" << member.group << ",\"words\":" << member.words << ",\"before\":" << member.before
                << ",\"after\":" << member.after << '}';
            first_member = false;
        }
        out << "]}";
    }
    out << "]}";
}
}
