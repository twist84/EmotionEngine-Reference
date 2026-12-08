#pragma once

#include "function_comparison_structural.hpp"
#include "function_comparison_linear.hpp"

namespace comparison_graph_change
{
constexpr std::size_t max_key_words = 32000000u;
using comparison_structural::s_member;
struct s_match
{
    std::size_t left_anchor, right_anchor, minimum_percent;
    std::size_t maximum_chain_difference = 0u, maximum_total_difference = 0u;
    std::vector<s_member> members;
};
struct s_report
{
    std::size_t observations = 0u, key_words = 0u, compared = 0u, cells = 0u;
    std::size_t partitions = 0u, ambiguous = 0u, missing = 0u, filtered = 0u;
    std::size_t unchanged = 0u, chain_rejected = 0u, similarity_rejected = 0u;
    std::vector<s_match> matches;
};

template<typename t_groups>
std::optional<s_report> observe(const t_groups& groups, std::size_t image_count,
    const comparison_iteration::s_report& iteration, const comparison_neighbourhood::s_report& neighbourhood,
    const comparison_structural::s_report& structural,
    std::size_t cell_limit, std::size_t observation_limit = comparison_neighbourhood::max_observations,
    std::size_t key_word_limit = max_key_words)
{
    const auto anchors = comparison_context::observe_anchors(groups, image_count);
    auto reserved = iteration.reserved;
    for (const auto* matches : {&neighbourhood.complete, &neighbourhood.partial})
    {
        for (const auto& match : *matches)
        {
            for (const auto& member : match.members)
            {
                reserved.emplace(member.image, member.entry);
            }
        }
    }
    for (const auto& match : structural.matches)
    {
        for (const auto& member : match.members)
        {
            reserved.emplace(member.image, member.entry);
        }
    }
    std::array<std::map<std::uint32_t, std::size_t>, 8> positions;
    for (const auto& [coordinate, id] : anchors.groups)
    {
        positions[coordinate.first].emplace(coordinate.second, id);
    }
    struct s_item
    {
        s_member member;
        const comparison_similarity::t_words* raw;
        bool pointer_only;
        comparison_linear::s_projection projection;
    };
    using t_bracket = std::pair<std::size_t, std::size_t>;
    using t_key = std::pair<t_bracket, comparison_structure::t_key>;
    std::map<t_key, std::vector<s_item>> partitions;
    s_report report;
    std::size_t group_index = 0u;
    for (const auto& [shape, group] : groups)
    {
        const auto topology = comparison_linear::project(shape);
        if (!topology)
        {
            return {};
        }
        for (const auto& [raw, variant] : group.exact)
        {
            for (const auto& member : variant)
            {
                if (report.observations == observation_limit)
                {
                    return {};
                }
                ++report.observations;
                const auto& image = positions[member.image];
                const auto right = image.lower_bound(member.entry);
                if (right == image.begin() || right == image.end() || right->first == member.entry)
                {
                    continue;
                }
                const auto left = std::prev(right);
                const auto cost = 2u * topology->key.size() + topology->chain_lengths.size();
                if (cost > key_word_limit - report.key_words)
                {
                    return {};
                }
                report.key_words += cost;
                // Include reserved, pointer-only, distant and short competitors before filtering.
                partitions[{{left->second, right->second}, topology->key}].push_back({
                    {member.image, group_index, 0u, member.entry, member.entry - left->first,
                        right->first - member.entry}, &raw, member.pointer_only, *topology});
            }
        }
        ++group_index;
    }
    auto remaining = cell_limit;
    for (const auto& [key, items] : partitions)
    {
        ++report.partitions;
        std::array<bool, 8> seen{};
        bool duplicate = false, valid = true;
        for (const auto& item : items)
        {
            const auto& m = item.member;
            duplicate = duplicate || seen[m.image];
            seen[m.image] = true;
            valid = valid && !item.pointer_only &&
                m.before <= comparison_neighbourhood::max_distance && m.after <= comparison_neighbourhood::max_distance &&
                !reserved.contains({m.image, m.entry});
        }
        if (duplicate)
        {
            ++report.ambiguous;
            continue;
        }
        if (items.size() != image_count)
        {
            ++report.missing;
            continue;
        }
        if (!valid)
        {
            ++report.filtered;
            continue;
        }
        s_match match{key.first.first, key.first.second, 100u, 0u, 0u, {}};
        for (std::size_t i = 0u; i < items.size() && valid; ++i)
        {
            for (std::size_t j = i + 1u; j < items.size() && valid; ++j)
            {
                const auto& left = items[i].projection;
                const auto& right = items[j].projection;
                if (!comparison_linear::compatible(left, right))
                {
                    valid = false;
                    break;
                }
                std::size_t total = 0u;
                for (std::size_t k = 0u; k < left.chain_lengths.size(); ++k)
                {
                    const auto a = left.chain_lengths[k], b = right.chain_lengths[k];
                    const auto difference = static_cast<std::size_t>(a > b ? a - b : b - a);
                    match.maximum_chain_difference = std::max(match.maximum_chain_difference, difference);
                    total += difference;
                }
                match.maximum_total_difference = std::max(match.maximum_total_difference, total);
            }
        }
        if (!valid)
        {
            ++report.chain_rejected;
            continue;
        }
        // Different lengths imply different original exact topology. At least
        // one pair must change; unchanged pairs may coexist in the group.
        if (match.maximum_total_difference == 0u)
        {
            ++report.unchanged;
            continue;
        }
        std::vector<comparison_similarity::t_words> words;
        for (const auto& item : items)
        {
            words.push_back(comparison_similarity::comparison_words(*item.raw));
            auto member = item.member;
            member.words = words.back().size();
            valid = valid && member.words >= comparison_similarity::min_words;
            match.members.push_back(member);
        }
        if (!valid)
        {
            ++report.filtered;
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
            report.matches.push_back(std::move(match));
        }
        else
        {
            ++report.similarity_rejected;
        }
    }
    report.cells = cell_limit - remaining;
    return report;
}

inline void write(std::ostream& out, const s_report& report)
{
    out << ",\"linear\":{\"max_distance\":" << comparison_neighbourhood::max_distance
        << ",\"min_words\":" << comparison_similarity::min_words << ",\"min_percent\":" << comparison_similarity::min_percent
        << ",\"max_chain_difference\":" << comparison_linear::max_chain_difference
        << ",\"max_total_difference\":" << comparison_linear::max_total_difference
        << ",\"partitions\":" << report.partitions << ",\"ambiguous\":" << report.ambiguous
        << ",\"missing\":" << report.missing << ",\"filtered\":" << report.filtered
        << ",\"unchanged\":" << report.unchanged << ",\"chain_rejected\":" << report.chain_rejected
        << ",\"similarity_rejected\":" << report.similarity_rejected
        << ",\"observations\":" << report.observations << ",\"key_words\":" << report.key_words
        << ",\"compared\":" << report.compared << ",\"cells\":" << report.cells << ",\"matches\":[";
    bool first = true;
    for (const auto& match : report.matches)
    {
        out << (first ? "" : ",") << "{\"left_anchor\":" << match.left_anchor << ",\"right_anchor\":" << match.right_anchor
            << ",\"minimum_percent\":" << match.minimum_percent
            << ",\"maximum_chain_difference\":" << match.maximum_chain_difference
            << ",\"maximum_total_difference\":" << match.maximum_total_difference << ",\"members\":[";
        first = false;
        bool first_member = true;
        for (const auto& member : match.members)
        {
            out << (first_member ? "" : ",") << "{\"image\":" << member.image << ",\"entry\":" << member.entry
                << ",\"group\":" << member.group << ",\"words\":" << member.words
                << ",\"before\":" << member.before << ",\"after\":" << member.after << '}';
            first_member = false;
        }
        out << "]}";
    }
    out << "]}";
}
}
