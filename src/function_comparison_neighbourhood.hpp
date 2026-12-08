#pragma once

#include "function_comparison_iteration.hpp"

#include <iterator>

namespace comparison_neighbourhood
{
constexpr std::uint32_t max_distance = 4096u;
constexpr std::size_t max_observations = 1000000u;
struct s_member
{
    std::size_t image;
    std::uint32_t entry, before, after;
};
struct s_match
{
    std::size_t group, left_anchor, right_anchor;
    bool bracketed;
    std::vector<s_member> members;
};
struct s_report
{
    std::size_t observations = 0u;
    std::vector<s_match> complete, partial;
};

template<typename t_groups>
std::optional<s_report> observe(const t_groups& groups, std::size_t image_count,
    const comparison_iteration::s_report& iteration)
{
    using t_member = typename t_groups::mapped_type::t_member;
    const auto anchors = comparison_context::observe_anchors(groups, image_count);
    auto reserved = iteration.reserved;
    s_report report;
    std::array<std::map<std::uint32_t, std::size_t>, 8> positions;
    for (const auto& [coordinate, id] : anchors.groups)
    {
        positions[coordinate.first].emplace(coordinate.second, id);
    }
    const auto available = [&](const auto& members)
    {
        return std::none_of(members.begin(), members.end(), [&](const auto& member)
        {
            return reserved.contains({member.image, member.entry});
        });
    };
    const auto reserve = [&](const auto& members)
    {
        for (const auto& member : members)
        {
            reserved.emplace(member.image, member.entry);
        }
    };
    std::size_t group_index = 0u;
    std::vector<s_match> partial_brackets;
    for (const auto& [shape, group] : groups)
    {
        (void)shape;
        if (group.words < 4u)
        {
            ++group_index;
            continue;
        }
        using t_item = std::pair<const t_member*, s_member>;
        std::map<std::pair<std::size_t, std::size_t>, std::vector<t_item>> partitions;
        std::vector<s_member> all;
        bool all_nonpointer = true;
        std::array<bool, 8> all_seen{};
        bool all_unique = true;
        for (const auto& [raw, variant] : group.exact)
        {
            (void)raw;
            for (const auto& member : variant)
            {
                if (report.observations == max_observations)
                {
                    return {};
                }
                ++report.observations;
                all_nonpointer = all_nonpointer && !member.pointer_only;
                all_unique = all_unique && !all_seen[member.image];
                all_seen[member.image] = true;
                all.push_back({member.image, member.entry, 0u, 0u});
                const auto& image = positions[member.image];
                const auto right = image.lower_bound(member.entry);
                if (right == image.begin() || right == image.end() || right->first == member.entry)
                {
                    continue;
                }
                const auto left = std::prev(right);
                // Partition before filtering, so a far-away duplicate cannot create uniqueness.
                partitions[{left->second, right->second}].push_back({&member,
                    {member.image, member.entry, member.entry - left->first, right->first - member.entry}});
            }
        }
        for (const auto& [bracket, items] : partitions)
        {
            if (items.size() < 2u || items.size() > image_count)
            {
                continue;
            }
            std::array<bool, 8> seen{};
            bool valid = true;
            s_match match{group_index, bracket.first, bracket.second, true, {}};
            for (const auto& [member, observation] : items)
            {
                valid = valid && !seen[member->image] && !member->pointer_only &&
                    observation.before <= max_distance && observation.after <= max_distance;
                seen[member->image] = true;
                match.members.push_back(observation);
            }
            if (!valid || !available(match.members))
            {
                continue;
            }
            if (match.members.size() == image_count)
            {
                reserve(match.members);
                report.complete.push_back(std::move(match));
            }
            else
            {
                partial_brackets.push_back(std::move(match));
            }
        }
        if (all_unique && all_nonpointer && all.size() >= 2u && all.size() < image_count && available(all))
        {
            reserve(all);
            report.partial.push_back({group_index, 0u, 0u, false, std::move(all)});
        }
        ++group_index;
    }
    for (auto& match : partial_brackets)
    {
        if (available(match.members))
        {
            reserve(match.members);
            report.partial.push_back(std::move(match));
        }
    }
    return report;
}

inline void write(std::ostream& out, const s_report& report)
{
    out << ",\"neighbourhood\":{\"max_distance\":" << max_distance
        << ",\"observations\":" << report.observations;
    const auto write_matches = [&](const auto& matches)
    {
        bool first = true;
        for (const auto& match : matches)
        {
            out << (first ? "" : ",") << "{\"group\":" << match.group << ",\"bracketed\":"
                << (match.bracketed ? "true" : "false");
            first = false;
            if (match.bracketed)
            {
                out << ",\"left_anchor\":" << match.left_anchor << ",\"right_anchor\":" << match.right_anchor;
            }
            out << ",\"members\":[";
            bool first_member = true;
            for (const auto& member : match.members)
            {
                out << (first_member ? "" : ",") << "{\"image\":" << member.image << ",\"entry\":" << member.entry;
                first_member = false;
                if (match.bracketed)
                {
                    out << ",\"before\":" << member.before << ",\"after\":" << member.after;
                }
                out << '}';
            }
            out << "]}";
        }
    };
    out << ",\"complete\":[";
    write_matches(report.complete);
    out << "],\"partial\":[";
    write_matches(report.partial);
    out << "]}";
}
}
