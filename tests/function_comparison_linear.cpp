#include "../src/function_comparison_linear.hpp"

#include <cstdlib>
#include <iostream>

namespace
{
using comparison_structure::t_key;
using comparison_linear::project;
using comparison_linear::compatible;
using comparison_linear::s_edge;

void check(bool condition, const char* label)
{
    if (!condition)
    {
        std::cerr << label << '\n';
        std::exit(1);
    }
}

void node(t_key& key, std::uint32_t boundary, std::uint32_t delay, std::initializer_list<s_edge> edges)
{
    key.insert(key.end(), {0x24420001u, boundary, delay});
    if (delay != 0u)
    {
        key.push_back(0u);
    }
    key.push_back(static_cast<std::uint32_t>(edges.size()));
    for (const auto& edge : edges)
    {
        key.insert(key.end(), {edge.kind, edge.executes_delay, edge.target});
    }
}

t_key chain(std::uint32_t extra)
{
    t_key key;
    for (std::uint32_t i = 0u; i <= extra; ++i)
    {
        node(key, 0u, 0u, {{0u, 0u, i + 1u}});
    }
    node(key, 2u, 1u, {});
    return key;
}

t_key diamond(bool inserted, bool annulled = false, bool swapped = false)
{
    t_key key;
    node(key, 1u, 1u, {{1u, 1u, 1u}, {2u, annulled ? 0u : 1u, 2u}});
    node(key, 0u, 0u, {{0u, 0u, inserted ? 4u : 3u}});
    node(key, 0u, 0u, {{0u, 0u, swapped ? 1u : 3u}});
    node(key, 2u, 1u, {});
    if (inserted)
    {
        node(key, 0u, 0u, {{0u, 0u, 3u}});
    }
    return key;
}
}

int main()
{
    const auto base = project(chain(0u));
    const auto four = project(chain(4u));
    const auto five = project(chain(5u));
    check(base && four && five, "chain projections");
    check(base->key == four->key && base->chain_lengths == t_key{0u} && four->chain_lengths == t_key{4u}, "linear contraction");
    check(compatible(*base, *four) && compatible(*four, *base), "symmetric exact chain bound");
    check(!compatible(*base, *five), "chain bound plus one");
    const auto branch = project(diamond(false));
    const auto longer = project(diamond(true));
    check(branch && longer && compatible(*branch, *longer), "diamond chain insertion");
    check(branch->chain_lengths == t_key{0u, 0u, 0u, 0u} &&
        longer->chain_lengths == t_key{0u, 0u, 1u, 0u}, "ordered edge lengths and join retained");
    const auto annulled = project(diamond(false, true));
    const auto swapped = project(diamond(false, false, true));
    check(annulled && !compatible(*branch, *annulled), "annulled path retained");
    check(swapped && !compatible(*branch, *swapped), "join topology retained");
    t_key call;
    node(call, 1u, 1u, {{3u, 1u, 0xffffffffu}, {4u, 1u, 1u}});
    node(call, 0u, 0u, {{0u, 0u, 2u}});
    node(call, 2u, 1u, {});
    const auto called = project(call);
    check(called && called->key[5] == 0xffffffffu && !compatible(*called, *branch), "call placeholder retained");
    t_key loop;
    node(loop, 0u, 0u, {{0u, 0u, 1u}});
    node(loop, 1u, 1u, {{1u, 1u, 0u}, {2u, 1u, 2u}});
    node(loop, 2u, 1u, {});
    const auto looped = project(loop);
    check(looped && looped->chain_lengths.size() == 3u, "back edge to entry retained");
    t_key disconnected = chain(0u);
    node(disconnected, 2u, 1u, {});
    check(!project(disconnected), "unreachable node refusal");
    t_key invalid;
    node(invalid, 0u, 0u, {{3u, 0u, 0xffffffffu}});
    check(!project(invalid), "linear external refusal");
    invalid.clear();
    node(invalid, 1u, 1u, {{3u, 1u, 0u}});
    check(!project(invalid), "call ordinal refusal");
    invalid.clear();
    node(invalid, 2u, 1u, {{1u, 1u, 0u}});
    check(!project(invalid), "indirect taken refusal");
    check(!project(t_key{}), "empty refusal");
    check(project(chain(1022u)).has_value() && !project(chain(1023u)), "node cap");
    auto total_a = *branch, total_b = *branch;
    total_a.chain_lengths.assign(5u, 0u);
    total_b.chain_lengths = {4u, 4u, 4u, 4u, 0u};
    check(compatible(total_a, total_b), "exact aggregate bound");
    total_b.chain_lengths.back() = 1u;
    check(!compatible(total_a, total_b), "aggregate bound plus one");
    for (unsigned i = 0u; i < 32u; ++i)
    {
        const auto repeat = project(diamond(true));
        check(repeat && repeat->key == longer->key && repeat->chain_lengths == longer->chain_lengths, "determinism");
    }
    return 0;
}
