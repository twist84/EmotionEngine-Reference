#pragma once

#include "function_comparison_addresses.hpp"
#include "function_comparison_similarity.hpp"

#include <set>

namespace comparison_iteration
{
using comparison_context::t_coordinate;
using comparison_context::s_context;
constexpr std::size_t max_rounds = 8u, max_work = 32000000u;
struct s_match
{
    std::size_t anchor, group, round;
    s_context evidence;
    std::vector<t_coordinate> members;
};
struct s_report
{
    std::size_t initial_anchors = 0u, rounds = 0u, work = 0u;
    bool converged = false;
    std::vector<s_match> matches;
    std::set<t_coordinate> reserved;
};

template<typename t_members>
bool full_unique(const t_members& members, std::size_t image_count)
{
    std::array<bool,8> seen{};
    bool unique = members.size() == image_count;
    for (const auto& member : members)
    {
        unique = unique && !seen[member.image];
        seen[member.image] = true;
    }
    return unique;
}

template<typename t_groups>
std::optional<s_report> observe(const t_groups& groups, std::size_t image_count,
    const comparison_addresses::t_groups& addresses, const comparison_similarity::s_report& similarity)
{
    using t_member = typename t_groups::mapped_type::t_member;
    auto anchors = comparison_context::observe_anchors(groups, image_count);
    s_report report;
    report.initial_anchors = anchors.count;
    std::set<t_coordinate> reserved;
    for (const auto& [shape, group] : groups)
    {
        (void)shape;
        std::vector<t_coordinate> coordinates;
        std::array<std::size_t,8> counts{};
        for (const auto& [raw, members] : group.exact)
        {
            (void)raw;
            for (const auto& member : members)
            {
                ++counts[member.image];
                coordinates.emplace_back(member.image, member.entry);
            }
        }
        if (std::all_of(counts.begin(), counts.begin() + static_cast<std::ptrdiff_t>(image_count),
            [](std::size_t count) { return count == 1u; }))
        {
            reserved.insert(coordinates.begin(), coordinates.end());
        }
    }
    const auto reserve = [&](const auto& members)
    {
        if (full_unique(members, image_count))
        {
            for (const auto& member : members)
            {
                reserved.emplace(member.image, member.entry);
            }
        }
    };
    for (const auto& [key, members] : addresses)
    {
        (void)key;
        reserve(members);
    }
    for (const auto& partition : similarity.partitions)
    {
        reserve(partition.members);
    }
    std::size_t next_anchor = groups.size();
    auto remaining = max_work;
    for (std::size_t round = 1u; round <= max_rounds; ++round)
    {
        std::vector<std::pair<std::size_t, const t_member*>> promote;
        std::set<t_coordinate> round_reserved;
        std::size_t group_index = 0u;
        for (const auto& [shape, group] : groups)
        {
            (void)shape;
            std::map<s_context, std::vector<const t_member*>> partitions;
            for (const auto& [raw, variant] : group.exact)
            {
                (void)raw;
                for (const auto& member : variant)
                {
                    s_context key;
                    const auto incoming = anchors.incoming.find({member.image, member.entry});
                    const auto incoming_count = incoming == anchors.incoming.end() ? 0u : incoming->second.size();
                    const auto cost = 1u + member.calls.size() + incoming_count;
                    if (cost > remaining)
                    {
                        return {};
                    }
                    remaining -= cost;
                    for (std::size_t i = 0u; i < member.calls.size(); ++i)
                    {
                        const auto found = anchors.groups.find({member.image, member.calls[i]});
                        if (found != anchors.groups.end())
                        {
                            key.outgoing.emplace_back(i, found->second);
                        }
                    }
                    if (incoming != anchors.incoming.end())
                    {
                        key.incoming = incoming->second;
                    }
                    if (!key.outgoing.empty() || !key.incoming.empty())
                    {
                        partitions[std::move(key)].push_back(&member);
                    }
                }
            }
            for (const auto& [key, members] : partitions)
            {
                if (members.size() != image_count)
                {
                    continue;
                }
                std::array<bool,8> seen{};
                bool unique = true, available = group.words >= 4u;
                for (const auto* member : members)
                {
                    unique = unique && !seen[member->image];
                    seen[member->image] = true;
                    available = available && !member->pointer_only && !reserved.contains({member->image, member->entry});
                }
                if (!unique)
                {
                    continue;
                }
                // Preserve even short or pointer-only full first-round context assignments.
                if (round == 1u || available)
                {
                    for (const auto* member : members)
                    {
                        round_reserved.emplace(member->image, member->entry);
                    }
                }
                if (!available)
                {
                    continue;
                }
                s_match match{next_anchor++, group_index, round, key, {}};
                for (const auto* member : members)
                {
                    match.members.emplace_back(member->image, member->entry);
                    promote.emplace_back(match.anchor, member);
                }
                report.matches.push_back(std::move(match));
            }
            ++group_index;
        }
        reserved.insert(round_reserved.begin(), round_reserved.end());
        report.rounds = round;
        if (promote.empty())
        {
            report.converged = true;
            break;
        }
        // Publish a whole round together; no same-round feedback.
        for (const auto& [id, member] : promote)
        {
            anchors.groups.emplace(t_coordinate{member->image, member->entry}, id);
            for (std::size_t i = 0u; i < member->calls.size(); ++i)
            {
                anchors.incoming[{member->image, member->calls[i]}].emplace_back(id, i);
            }
        }
    }
    report.work = max_work - remaining;
    report.reserved = std::move(reserved);
    return report;
}

inline void write(std::ostream& out, const s_report& report)
{
    out << ",\"iteration\":{\"initial_anchors\":" << report.initial_anchors
        << ",\"max_rounds\":" << max_rounds << ",\"rounds\":" << report.rounds
        << ",\"converged\":" << (report.converged ? "true" : "false") << ",\"work\":" << report.work
        << ",\"matches\":[";
    bool first = true;
    for (const auto& match : report.matches)
    {
        out << (first ? "" : ",") << "{\"anchor\":" << match.anchor << ",\"group\":" << match.group
            << ",\"round\":" << match.round << ",\"outgoing_evidence\":[";
        first = false;
        const auto write_evidence = [&](const auto& evidence)
        {
            bool first_item = true;
            for (const auto& [a, b] : evidence)
            {
                out << (first_item ? "" : ",") << '[' << a << ',' << b << ']';
                first_item = false;
            }
        };
        write_evidence(match.evidence.outgoing);
        out << "],\"incoming_evidence\":[";
        write_evidence(match.evidence.incoming);
        out << "],\"members\":[";
        bool first_member = true;
        for (const auto& [image, entry] : match.members)
        {
            out << (first_member ? "" : ",") << "{\"image\":" << image << ",\"entry\":" << entry << '}';
            first_member = false;
        }
        out << "]}";
    }
    out << "]}";
}
}
