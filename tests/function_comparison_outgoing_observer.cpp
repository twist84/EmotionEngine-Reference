#include "../src/function_comparison_outgoing_observer.hpp"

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
    t_key calls;
};
struct s_group
{
    using t_member = s_member;
    std::size_t words = 0u;
    std::map<t_key, std::vector<s_member>> exact;
};
using t_groups = std::map<t_key, s_group>;
constexpr std::uint32_t left = 0x1000u, body = 0x1c00u, right = 0x2800u;

void check(bool condition, const char* label)
{
    if (!condition)
    {
        std::cerr << label << '\n';
        std::exit(1);
    }
}

void add(t_groups& groups, std::size_t image, std::uint32_t entry, std::uint32_t seed,
    std::uint32_t target = 0u, bool pointer = false, bool short_body = false)
{
    t_key shape, raw;
    const auto count = target ? 8u : 4u;
    for (std::uint32_t i = 0u; i < count; ++i)
    {
        const auto word = short_body ? 0u : 0x24420000u + i + (i == 0u ? seed : 0u);
        raw.push_back(word);
        shape.insert(shape.end(), {word, 0u, 0u, 1u, 0u, 0u, i + 1u});
    }
    if (target)
    {
        raw.insert(raw.end(), {0x0c000000u | (target >> 2u), 0u});
        shape.insert(shape.end(), {0x0c000000u, 1u, 1u, 0u, 2u, 3u, 1u, 0xffffffffu, 4u, 1u, count + 1u});
    }
    raw.insert(raw.end(), {0x03e00008u, 0u});
    shape.insert(shape.end(), {0x03e00008u, 2u, 1u, 0u, 0u});
    auto& group = groups[shape];
    group.words = raw.size();
    group.exact[raw].push_back({image, entry, pointer, target ? t_key{target} : t_key{}});
}

t_groups fixture()
{
    t_groups groups;
    for (std::size_t i = 0u; i < 2u; ++i)
    {
        add(groups, i, left, 100u);
        add(groups, i, right, 200u);
        add(groups, i, body, static_cast<std::uint32_t>(i + 20u), left);
    }
    add(groups, 0u, body + 4u, 20u, right);
    return groups;
}
}

int main()
{
    using namespace comparison_outgoing_observer;
    comparison_iteration::s_report iteration;
    comparison_neighbourhood::s_report neighbourhood;
    comparison_structural::s_report structural;
    comparison_graph_change::s_report linear;
    const auto baseline = fixture();
    const auto run = [&](const t_groups& groups, std::size_t cells = 100u,
        comparison_outgoing::s_budget limits = {}, std::size_t topology = 1000u)
    {
        return observe(groups, 2u, iteration, neighbourhood, structural, linear, cells, limits, topology);
    };
    const auto positive = run(baseline, 100u, {7u, 3u, 3u}, 180u);
    check(positive && positive->candidates.size() == 1u && positive->observations == 7u &&
        positive->topology_words == 180u && positive->call_slots == 3u && positive->call_keys == 3u &&
        positive->cells == 100u && positive->unique == 1u, "exact five work budgets");
    check(positive->candidates.front().body.minimum_percent == 90u &&
        positive->candidates.front().distinct_anchors == 1u, "single-anchor candidate evidence");
    check(!run(baseline, 99u), "cells minus one");
    check(!run(baseline, 100u, {6u, 3u, 3u}), "observations minus one");
    check(!run(baseline, 100u, {7u, 2u, 3u}), "slots minus one");
    check(!run(baseline, 100u, {7u, 3u, 2u}), "keys minus one");
    check(!run(baseline, 100u, {7u, 3u, 3u}, 179u), "topology minus one");
    const auto filtered = [&]()
    {
        const auto result = run(baseline);
        check(result && result->candidates.empty() && result->filtered == 1u && result->unique == 1u,
            "reservation filters only after uniqueness");
    };
    iteration.reserved.emplace(1u, body);
    filtered();
    iteration.reserved.clear();
    for (auto* matches : {&neighbourhood.complete, &neighbourhood.partial})
    {
        matches->push_back({0u, 0u, 0u, true, {{1u, body, 0u, 0u}}});
        filtered();
        matches->clear();
    }
    structural.matches.push_back({0u, 0u, 100u, {{1u, 0u, 10u, body, 0u, 0u}}});
    filtered();
    structural.matches.clear();
    linear.matches.push_back({0u, 0u, 100u, 1u, 1u, {{1u, 0u, 10u, body, 0u, 0u}}});
    filtered();
    linear.matches.clear();
    for (unsigned i = 0u; i < 4u; ++i)
    {
        auto groups = baseline;
        const auto entry = i == 3u ? left + 4u : body + 8u;
        add(groups, 0u, entry, 20u, left, i == 1u, i == 2u);
        if (i == 0u)
        {
            iteration.reserved.emplace(0u, entry);
        }
        const auto result = run(groups);
        check(result && result->candidates.empty() && result->unique == 0u,
            "reserved/pointer/short/distant competitor blocks uniqueness");
        iteration.reserved.clear();
    }
    auto groups = baseline;
    add(groups, 0u, body + 8u, 20u, 0x9000u, true);
    const auto unknown = run(groups);
    check(unknown && unknown->unresolved == 1u && unknown->candidates.empty(), "unknown outsider blocks parent");
    groups = baseline;
    groups[{1u}] = {1u, {}};
    check(!run(groups), "malformed shape refusal");
    std::ostringstream a, b;
    write(a, *positive);
    const auto repeat = run(baseline);
    check(repeat.has_value(), "repeat report");
    write(b, *repeat);
    check(a.str() == b.str(), "deterministic serialization");
    return 0;
}
