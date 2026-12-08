#include "../src/function_comparison_structural.hpp"

#include <cstdlib>
#include <iostream>
#include <sstream>

namespace
{
using t_key = comparison_structure::t_key;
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

t_key shape(const t_key& words)
{
    t_key key;
    for (std::size_t i = 0u; i < words.size(); ++i)
    {
        const bool terminal = i + 1u == words.size();
        key.insert(key.end(), {words[i], terminal ? 3u : 0u, 0u, terminal ? 0u : 1u});
        if (!terminal)
        {
            key.insert(key.end(), {0u, 0u, static_cast<std::uint32_t>(i + 1u)});
        }
    }
    return key;
}

void add(t_groups& groups, const t_key& words, std::size_t image, std::uint32_t entry, bool pointer = false)
{
    auto& group = groups[shape(words)];
    group.words = words.size();
    group.exact[words].push_back({image, entry, pointer, {}});
}

t_key body_words(std::size_t image)
{
    t_key words{1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u};
    words[image] = static_cast<std::uint32_t>(20u + image);
    return words;
}

t_groups fixture()
{
    t_groups groups;
    for (std::size_t i = 0u; i < images; ++i)
    {
        add(groups, {101u, 102u, 103u, 104u}, i, left);
        add(groups, {201u, 202u, 203u, 204u}, i, right);
        add(groups, body_words(i), i, body);
    }
    return groups;
}
}

int main()
{
    using comparison_structural::observe;
    comparison_iteration::s_report iteration;
    comparison_neighbourhood::s_report neighbourhood;
    const auto baseline = fixture();
    const auto positive = observe(baseline, images, iteration, neighbourhood, 300u);
    check(positive && positive->matches.size() == 1u && positive->compared == 1u &&
        positive->cells == 300u && positive->observations == 9u && positive->key_words == 171u,
        "exact work accounting and boundary success");
    check(positive->matches.front().minimum_percent == 80u, "all pairs exact threshold");
    for (const auto& member : positive->matches.front().members)
    {
        check(member.entry == body && member.before == 3072u && member.after == 3072u &&
            member.words == 10u, "member provenance");
    }
    check(observe(baseline, images, iteration, neighbourhood, 300u, 9u, 171u).has_value(),
        "exact observation and key budgets");
    check(!observe(baseline, images, iteration, neighbourhood, 299u), "cell budget minus one");
    check(!observe(baseline, images, iteration, neighbourhood, 300u, 8u), "observation budget minus one");
    check(!observe(baseline, images, iteration, neighbourhood, 300u, 9u, 170u), "key budget minus one");
    const auto empty_matches = [&](const t_groups& groups, const char* label)
    {
        const auto report = observe(groups, images, iteration, neighbourhood, 1000u);
        check(report && report->matches.empty(), label);
    };
    iteration.reserved.emplace(1u, body);
    empty_matches(baseline, "iteration reservation");
    iteration.reserved.clear();
    for (auto* matches : {&neighbourhood.complete, &neighbourhood.partial})
    {
        matches->push_back({0u, 0u, 0u, false, {{1u, body, 0u, 0u}}});
        empty_matches(baseline, "neighbourhood reservation");
        matches->clear();
    }
    auto duplicate = baseline;
    add(duplicate, body_words(0u), 0u, body + 4u);
    empty_matches(duplicate, "duplicate candidate");
    iteration.reserved.emplace(0u, body + 4u);
    empty_matches(duplicate, "reserved competitor still blocks uniqueness");
    iteration.reserved.clear();
    duplicate = baseline;
    add(duplicate, body_words(0u), 0u, body + 4u, true);
    empty_matches(duplicate, "pointer-only competitor still blocks uniqueness");
    duplicate = baseline;
    add(duplicate, body_words(0u), 0u, left + 4u);
    empty_matches(duplicate, "distant competitor still blocks uniqueness");
    duplicate = baseline;
    duplicate[shape(body_words(0u))].exact[body_words(0u)].front().pointer_only = true;
    empty_matches(duplicate, "pointer-only candidate");
    duplicate = baseline;
    duplicate[shape(body_words(0u))].exact[body_words(0u)].front().entry = left + 4u;
    empty_matches(duplicate, "distant candidate");
    duplicate = baseline;
    duplicate.erase(shape(body_words(2u)));
    empty_matches(duplicate, "missing image");
    duplicate = baseline;
    duplicate.erase(shape(body_words(2u)));
    auto changed = body_words(2u);
    changed[3] = 90u;
    add(duplicate, changed, 2u, body);
    empty_matches(duplicate, "one failing pair rejects full group");
    duplicate = baseline;
    duplicate.erase(shape(body_words(2u)));
    changed = body_words(2u);
    changed[3] = changed[4] = changed[5] = 0u;
    add(duplicate, changed, 2u, body);
    empty_matches(duplicate, "short non-NOP body");
    duplicate = baseline;
    duplicate[{1u}] = {1u, {}};
    check(!observe(duplicate, images, iteration, neighbourhood, 1000u), "malformed shape refusal");
    std::ostringstream first, second;
    comparison_structural::write(first, *positive);
    comparison_structural::write(second, *observe(baseline, images, iteration, neighbourhood, 300u));
    check(first.str() == second.str(), "deterministic report");
    return 0;
}
