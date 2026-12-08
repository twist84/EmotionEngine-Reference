#pragma once

#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <map>
#include <ostream>
#include <utility>
#include <vector>

namespace comparison_context
{
using t_coordinate = std::pair<std::size_t, std::uint32_t>;
using t_observation = std::pair<std::size_t, std::size_t>;
struct s_context
{
    std::vector<t_observation> outgoing, incoming;
    auto operator<=>(const s_context&) const = default;
};

struct s_anchors
{
    std::map<t_coordinate, std::size_t> groups;
    std::map<t_coordinate, std::vector<t_observation>> incoming;
    std::size_t count = 0u;
};

template<typename t_groups>
s_anchors observe_anchors(const t_groups& groups, std::size_t image_count)
{
    using t_member = typename t_groups::mapped_type::t_member;
    s_anchors result;
    auto& anchors = result.groups;
    std::vector<const t_member*> anchor_members;
    std::size_t group_index = 0u, anchor_count = 0u;
    for (const auto& [shape, group] : groups)
    {
        (void)shape;
        std::array<const t_member*,8> members{};
        bool unique = group.words >= 4u;
        for (const auto& [raw, variant] : group.exact)
        {
            (void)raw;
            for (const auto& member : variant)
            {
                if (members[member.image] || member.pointer_only)
                {
                    unique = false;
                }
                members[member.image] = &member;
            }
        }
        for (std::size_t i = 0u; i < image_count; ++i)
        {
            unique = unique && members[i] != nullptr;
        }
        if (unique)
        {
            ++anchor_count;
            for (std::size_t i = 0u; i < image_count; ++i)
            {
                const auto* member = members[i];
                anchors.emplace(t_coordinate{i, member->entry}, group_index);
                anchor_members.push_back(member);
            }
        }
        ++group_index;
    }
    auto& incoming = result.incoming;
    for (const auto* member : anchor_members)
    {
        const auto id = anchors.at({member->image, member->entry});
        for (std::size_t i = 0u; i < member->calls.size(); ++i)
        {
            incoming[{member->image, member->calls[i]}].emplace_back(id, i);
        }
    }
    result.count = anchor_count;
    return result;
}

template<typename t_groups>
void write(std::ostream& out, const t_groups& groups, std::size_t image_count)
{
    using t_member = typename t_groups::mapped_type::t_member;
    const auto observations = observe_anchors(groups, image_count);
    const auto& anchors = observations.groups;
    const auto& incoming = observations.incoming;
    const auto anchor_count = observations.count;
    std::size_t group_index = 0u;
    out << ",\"context\":{\"anchor_groups\":" << anchor_count << ",\"partitions\":[";
    bool first = true;
    for (const auto& [shape, group] : groups)
    {
        (void)shape;
        std::map<s_context, std::vector<const t_member*>> partitions;
        std::array<std::size_t,8> counts{};
        for (const auto& [raw, variant] : group.exact)
        {
            (void)raw;
            for (const auto& member : variant)
            {
                ++counts[member.image];
                s_context key;
                for (std::size_t i = 0u; i < member.calls.size(); ++i)
                {
                    const auto found = anchors.find({member.image, member.calls[i]});
                    if (found != anchors.end())
                    {
                        key.outgoing.emplace_back(i, found->second);
                    }
                }
                const auto found = incoming.find({member.image, member.entry});
                if (found != incoming.end())
                {
                    key.incoming = found->second;
                }
                if (!key.incoming.empty() || !key.outgoing.empty())
                {
                    partitions[std::move(key)].push_back(&member);
                }
            }
        }
        bool duplicate = false;
        for (const auto count : counts)
        {
            duplicate = duplicate || count > 1u;
        }
        for (const auto& [key, members] : partitions)
        {
            if (members.size() < 2u)
            {
                continue;
            }
            std::array<std::size_t,8> occurrences{};
            std::size_t present = 0u;
            bool unique = true;
            for (const auto* member : members)
            {
                auto& count = occurrences[member->image];
                if (count++ == 0u)
                {
                    ++present;
                }
                else
                {
                    unique = false;
                }
            }
            if (present < 2u)
            {
                continue;
            }
            out << (first ? "" : ",") << "{\"group\":" << group_index
                << ",\"base_duplicate\":" << (duplicate ? "true" : "false")
                << ",\"unique\":" << (unique ? "true" : "false")
                << ",\"images\":" << present << ",\"outgoing\":" << key.outgoing.size()
                << ",\"incoming\":" << key.incoming.size() << ",\"outgoing_evidence\":[";
            const auto write_evidence = [&](const auto& evidence)
            {
                bool first_evidence = true;
                for (const auto& [a, b] : evidence)
                {
                    out << (first_evidence ? "" : ",") << '[' << a << ',' << b << ']';
                    first_evidence = false;
                }
            };
            write_evidence(key.outgoing);
            out << "],\"incoming_evidence\":[";
            write_evidence(key.incoming);
            out << "],\"members\":[";
            first = false;
            bool first_member = true;
            for (const auto* member : members)
            {
                out << (first_member ? "" : ",") << "{\"image\":" << member->image
                    << ",\"entry\":" << member->entry << '}';
                first_member = false;
            }
            out << "]}";
        }
        ++group_index;
    }
    out << "]}";
}
}
