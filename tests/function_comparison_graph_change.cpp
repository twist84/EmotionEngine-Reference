#include "../src/function_comparison_graph_change.hpp"

#include <cstdlib>
#include <iostream>
#include <sstream>

namespace
{
using comparison_structure::t_key;
struct s_member
{
    std::size_t image;
    std::uint32_t entry;
    bool pointer_only;
    std::vector<std::uint32_t> calls;
};
struct s_group
{
    using t_member = s_member;
    std::size_t words;
    std::map<t_key, std::vector<s_member>> exact;
};
using t_groups = std::map<t_key, s_group>;
constexpr std::size_t images = 3u;
constexpr std::uint32_t left = 0x1000u, body = 0x1c00u, right = 0x2800u;

void check(bool condition, const char* label)
{
    if (!condition)
    {
        std::cerr << label << '\n';
        std::exit(1);
    }
}

// Each chain ends at a retained transfer; its successor starts the next chain.
// The final chain ends at an indirect return. Raw words include delay slots.
void add(t_groups& groups, const t_key& lengths, std::size_t image, std::uint32_t entry,
    std::uint32_t seed = 1u, bool pointer = false, bool annulled = false)
{
    t_key key, raw;
    std::uint32_t ordinal = 0u;
    for (std::size_t i = 0u; i < lengths.size(); ++i)
    {
        for (std::uint32_t j = 0u; j < lengths[i]; ++j)
        {
            const auto word = seed + static_cast<std::uint32_t>(i) * 100u + j;
            key.insert(key.end(), {word, 0u, 0u, 1u, 0u, 0u, ++ordinal});
            raw.push_back(word);
        }
        const bool terminal = i + 1u == lengths.size();
        const auto word = terminal ? 0x03e00008u : 0x10000001u;
        key.insert(key.end(), {word, terminal ? 2u : 1u, 1u, 0u, terminal ? 0u : 1u});
        raw.insert(raw.end(), {word, 0u});
        ++ordinal;
        if (!terminal)
        {
            key.insert(key.end(), {1u, annulled ? 0u : 1u, ordinal});
        }
    }
    auto& group = groups[key];
    group.words = raw.size();
    group.exact[raw].push_back({image, entry, pointer, {}});
}

t_groups fixture(const t_key& a = {7u}, const t_key& b = {7u}, const t_key& c = {9u},
    std::uint32_t last_seed = 1u, std::uint32_t middle_seed = 1u, bool last_annulled = false)
{
    t_groups groups;
    for (std::size_t i = 0u; i < images; ++i)
    {
        add(groups, {3u}, i, left, 1000u);
        add(groups, {3u}, i, right, 2000u);
    }
    add(groups, a, 0u, body);
    add(groups, b, 1u, body, middle_seed);
    add(groups, c, 2u, body, last_seed, false, last_annulled);
    return groups;
}
}

int main()
{
    using comparison_graph_change::observe;
    comparison_iteration::s_report iteration;
    comparison_neighbourhood::s_report neighbourhood;
    comparison_structural::s_report structural;
    const auto baseline = fixture();
    const auto positive = observe(baseline, images, iteration, neighbourhood, structural, 224u, 9u, 57u);
    check(positive && positive->matches.size() == 1u && positive->compared == 1u &&
        positive->cells == 224u && positive->observations == 9u && positive->key_words == 57u,
        "exact observation/key/cell boundaries");
    const auto& match = positive->matches.front();
    check(match.minimum_percent == 80u && match.maximum_chain_difference == 2u &&
        match.maximum_total_difference == 2u, "exact similarity and common word thresholds");
    check(!observe(baseline, images, iteration, neighbourhood, structural, 223u, 9u, 57u), "cell minus one");
    check(!observe(baseline, images, iteration, neighbourhood, structural, 224u, 8u, 57u), "observation minus one");
    check(!observe(baseline, images, iteration, neighbourhood, structural, 224u, 9u, 56u), "key minus one");
    const auto rejected = [&](const t_groups& groups, std::size_t comparison_graph_change::s_report::*counter, const char* label)
    {
        const auto report = observe(groups, images, iteration, neighbourhood, structural, 1000000u);
        check(report && report->matches.empty() && (*report).*counter != 0u, label);
    };
    using s_report = comparison_graph_change::s_report;
    iteration.reserved.emplace(1u, body);
    rejected(baseline, &s_report::filtered, "iteration reservation");
    iteration.reserved.clear();
    for (auto* matches : {&neighbourhood.complete, &neighbourhood.partial})
    {
        matches->push_back({0u, 0u, 0u, false, {{1u, body, 0u, 0u}}});
        rejected(baseline, &s_report::filtered, "neighbourhood reservation");
        matches->clear();
    }
    structural.matches.push_back({0u, 0u, 100u, {{1u, 0u, 8u, body, 0u, 0u}}});
    rejected(baseline, &s_report::filtered, "structural reservation");
    structural.matches.clear();
    auto duplicate = baseline;
    add(duplicate, {7u}, 0u, body + 4u);
    rejected(duplicate, &s_report::ambiguous, "duplicate candidate");
    iteration.reserved.emplace(0u, body + 4u);
    rejected(duplicate, &s_report::ambiguous, "reserved competitor");
    iteration.reserved.clear();
    duplicate = baseline;
    add(duplicate, {7u}, 0u, body + 4u, 1u, true);
    rejected(duplicate, &s_report::ambiguous, "pointer-only competitor");
    duplicate = baseline;
    add(duplicate, {2u}, 0u, body + 4u);
    rejected(duplicate, &s_report::ambiguous, "short competitor");
    duplicate = baseline;
    add(duplicate, {7u}, 0u, left + 4u);
    rejected(duplicate, &s_report::ambiguous, "distant competitor");
    duplicate = baseline;
    for (auto& [key, group] : duplicate)
    {
        (void)key;
        for (auto& [raw, members] : group.exact)
        {
            (void)raw;
            for (auto& member : members)
            {
                if (member.image == 2u && member.entry == body)
                {
                    member.pointer_only = true;
                }
            }
        }
    }
    rejected(duplicate, &s_report::filtered, "pointer-only member");
    duplicate = baseline;
    for (auto& [key, group] : duplicate)
    {
        (void)key;
        for (auto& [raw, members] : group.exact)
        {
            (void)raw;
            for (auto& member : members)
            {
                if (member.image == 2u && member.entry == body)
                {
                    member.entry = left + 4u;
                }
            }
        }
    }
    rejected(duplicate, &s_report::filtered, "distant member");
    duplicate = baseline;
    for (auto& [key, group] : duplicate)
    {
        (void)key;
        for (auto& [raw, members] : group.exact)
        {
            (void)raw;
            std::erase_if(members, [](const auto& member) { return member.image == 2u && member.entry == body; });
        }
    }
    rejected(duplicate, &s_report::missing, "missing image");
    rejected(fixture({6u}, {6u}, {8u}), &s_report::filtered, "short non-NOP member");
    rejected(fixture({7u}, {7u}, {10u}), &s_report::similarity_rejected, "below similarity threshold");
    rejected(fixture({20u}, {22u}, {25u}), &s_report::chain_rejected, "one failing chain pair");
    rejected(fixture({7u}, {7u}, {9u}, 500u), &s_report::similarity_rejected, "unrelated body");
    rejected(fixture({9u}, {9u}, {10u}, 3u, 2u), &s_report::similarity_rejected,
        "one failing similarity pair");
    rejected(fixture({7u}, {7u}, {7u}, 2u), &s_report::unchanged, "unchanged topology");
    rejected(fixture({8u, 8u}, {8u, 8u}, {9u, 8u}, 1u, 1u, true), &s_report::missing,
        "changed delay execution splits partition");
    const auto distributed = fixture({20u, 20u, 20u, 20u, 20u}, {22u, 22u, 22u, 22u, 20u},
        {24u, 24u, 24u, 24u, 20u});
    const auto exact = observe(distributed, images, iteration, neighbourhood, structural, 1000000u);
    check(exact && exact->matches.size() == 1u && exact->matches.front().maximum_chain_difference == 4u &&
        exact->matches.front().maximum_total_difference == 16u, "distributed exact chain and total bounds");
    rejected(fixture({20u, 20u, 20u, 20u, 20u}, {22u, 22u, 22u, 22u, 20u},
        {24u, 24u, 24u, 24u, 21u}), &s_report::chain_rejected, "aggregate plus one");
    duplicate = baseline;
    duplicate[{1u}] = {1u, {}};
    check(!observe(duplicate, images, iteration, neighbourhood, structural, 1000u), "malformed shape refusal");
    std::ostringstream first, second;
    comparison_graph_change::write(first, *positive);
    comparison_graph_change::write(second, *observe(baseline, images, iteration, neighbourhood, structural, 224u));
    check(first.str() == second.str(), "deterministic report");
    return 0;
}
