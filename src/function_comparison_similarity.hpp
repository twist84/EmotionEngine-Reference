#pragma once

#include "function_comparison_context.hpp"

#include <algorithm>
#include <optional>

namespace comparison_similarity
{
constexpr std::size_t max_cells = 64000000u;
constexpr std::size_t min_words = 8u;
constexpr std::size_t min_percent = 80u;
using t_words = std::vector<std::uint32_t>;
using t_context = std::vector<comparison_context::t_observation>;
struct s_candidate
{
    std::size_t image, group;
    std::uint32_t entry;
    t_words words;
};
struct s_partition
{
    t_context incoming;
    std::vector<s_candidate> members;
    std::size_t minimum_percent;
};
struct s_report
{
    std::size_t contexts = 0u, compared = 0u, cells = 0u;
    std::vector<s_partition> partitions;
};

// NOP padding is not discriminating evidence. All other fields remain
// exact except the absolute J/JAL target bits, as in the base shape pass.
inline t_words comparison_words(const t_words& raw)
{
    t_words words;
    for (const auto word : raw)
    {
        if (word != 0u)
        {
            const auto op = word >> 26u;
            words.push_back(op == 2u || op == 3u ? word & 0xfc000000u : word);
        }
    }
    return words;
}

inline std::optional<std::size_t> common_words(const t_words& left, const t_words& right,
    std::size_t& remaining)
{
    if (!right.empty() && left.size() > remaining / right.size())
    {
        return {};
    }
    remaining -= left.size() * right.size();
    std::vector<std::size_t> row(right.size() + 1u);
    for (const auto a : left)
    {
        std::size_t diagonal = 0u;
        for (std::size_t j = 0u; j < right.size(); ++j)
        {
            const auto previous = row[j + 1u];
            row[j + 1u] = a == right[j] ? diagonal + 1u : std::max(row[j], previous);
            diagonal = previous;
        }
    }
    return row.back();
}

template<typename t_groups>
std::optional<s_report> observe(const t_groups& groups, std::size_t image_count,
    std::size_t cell_limit = max_cells)
{
    const auto anchors = comparison_context::observe_anchors(groups, image_count);
    std::map<t_context, std::vector<s_candidate>> contexts;
    std::size_t group_index = 0u;
    for (const auto& [shape, group] : groups)
    {
        (void)shape;
        std::array<std::size_t,8> occurrences{};
        for (const auto& [raw, variant] : group.exact)
        {
            (void)raw;
            for (const auto& member : variant)
            {
                ++occurrences[member.image];
            }
        }
        bool complete_unique = true;
        for (std::size_t i = 0u; i < image_count; ++i)
        {
            complete_unique = complete_unique && occurrences[i] == 1u;
        }
        if (!complete_unique)
        {
            for (const auto& [raw, variant] : group.exact)
            {
                const auto words = comparison_words(raw);
                if (words.size() < min_words)
                {
                    continue;
                }
                for (const auto& member : variant)
                {
                    const auto found = anchors.incoming.find({member.image, member.entry});
                    if (!member.pointer_only && found != anchors.incoming.end() && !found->second.empty())
                    {
                        contexts[found->second].push_back({member.image, group_index, member.entry, words});
                    }
                }
            }
        }
        ++group_index;
    }
    s_report report;
    report.contexts = contexts.size();
    auto remaining = cell_limit;
    for (auto& [incoming, members] : contexts)
    {
        if (members.size() < 2u || members.size() > image_count)
        {
            continue;
        }
        std::array<bool,8> seen{};
        bool unique = true, changed = false;
        for (const auto& member : members)
        {
            unique = unique && !seen[member.image];
            seen[member.image] = true;
            changed = changed || member.group != members.front().group;
        }
        if (!unique || !changed)
        {
            continue;
        }
        ++report.compared;
        std::size_t minimum = 100u;
        for (std::size_t i = 0u; i < members.size() && minimum >= min_percent; ++i)
        {
            for (std::size_t j = i + 1u; j < members.size() && minimum >= min_percent; ++j)
            {
                const auto& left = members[i].words;
                const auto& right = members[j].words;
                const auto longest = std::max(left.size(), right.size());
                if (100u * std::min(left.size(), right.size()) < min_percent * longest)
                {
                    minimum = 0u;
                    break;
                }
                const auto common = common_words(left, right, remaining);
                if (!common)
                {
                    return {};
                }
                minimum = *common < min_words ? 0u : std::min(minimum, 100u * *common / longest);
            }
        }
        if (minimum >= min_percent)
        {
            report.partitions.push_back({incoming, std::move(members), minimum});
        }
    }
    report.cells = cell_limit - remaining;
    return report;
}

inline void write(std::ostream& out, const s_report& report)
{
    out << ",\"similarity\":{\"min_percent\":" << min_percent << ",\"min_words\":" << min_words
        << ",\"contexts\":" << report.contexts << ",\"compared\":" << report.compared
        << ",\"cells\":" << report.cells << ",\"partitions\":[";
    bool first = true;
    for (const auto& partition : report.partitions)
    {
        out << (first ? "" : ",") << "{\"minimum_percent\":" << partition.minimum_percent
            << ",\"incoming_evidence\":[";
        first = false;
        bool first_item = true;
        for (const auto& [group, ordinal] : partition.incoming)
        {
            out << (first_item ? "" : ",") << '[' << group << ',' << ordinal << ']';
            first_item = false;
        }
        out << "],\"members\":[";
        first_item = true;
        for (const auto& member : partition.members)
        {
            out << (first_item ? "" : ",") << "{\"image\":" << member.image << ",\"entry\":"
                << member.entry << ",\"group\":" << member.group << ",\"words\":" << member.words.size() << '}';
            first_item = false;
        }
        out << "]}";
    }
    out << "]}";
}
}
