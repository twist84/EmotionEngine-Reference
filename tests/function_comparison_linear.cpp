#include "../src/function_comparison_walk.hpp"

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

struct s_walk
{
    t_key shape, raw, calls;
    std::vector<std::size_t> offsets;
};

s_walk walk(std::initializer_list<std::uint32_t> words)
{
    namespace a = ee_reference::analysis;
    constexpr std::uint32_t entry = 0x1000u;
    const t_key code(words);
    const auto flow = a::inspect_ee_flow(entry, [&](std::uint32_t pc) -> std::optional<std::uint32_t>
    {
        if (pc >= entry && (pc - entry) % 4u == 0u && (pc - entry) / 4u < code.size())
        {
            return code[(pc - entry) / 4u];
        }
        return {};
    }, {}, 1024u, a::e_ee_flow_policy::intraprocedural_candidates);
    check(flow.has_value(), "native walk");
    std::map<std::uint32_t, std::uint32_t> indices;
    for (std::size_t i = 0u; i < flow->nodes.size(); ++i)
    {
        indices.emplace(flow->nodes[i].pc, static_cast<std::uint32_t>(i));
    }
    s_walk result;
    check(comparison_walk::serialize(*flow, indices, result.shape, result.raw, result.calls,
        result.offsets, true, true), "native serializer");
    return result;
}

void check_native_walks()
{
    const auto simple = walk({0x24420001u, 0x03e00008u, 0u});
    check(simple.shape == t_key{0x24420001u, 0u, 0u, 1u, 0u, 0u, 1u,
        0x03e00008u, 2u, 1u, 0u, 0u}, "native linear and indirect encoding");
    check(simple.raw == t_key{0x24420001u, 0x03e00008u, 0u} &&
        simple.offsets == std::vector<std::size_t>{0u, 7u} && simple.calls.empty(), "raw and offset encoding");
    const auto base = project(simple.shape);
    const auto inserted = project(walk({0x24420001u, 0x24420002u, 0x03e00008u, 0u}).shape);
    check(base && inserted && compatible(*base, *inserted) && inserted->chain_lengths == t_key{1u},
        "native chain insertion");
    const auto branch = project(walk({0x10000003u, 0u, 0x24420001u, 0x24420002u,
        0x24420003u, 0x03e00008u, 0u}).shape);
    const auto likely = project(walk({0x50000003u, 0u, 0x24420001u, 0x24420002u,
        0x24420003u, 0x03e00008u, 0u}).shape);
    check(branch && likely && !compatible(*branch, *likely) &&
        branch->chain_lengths == t_key{0u, 0u, 0u, 1u}, "native join and branch annulment");
    const auto direct = walk({0x0c000800u, 0u, 0x03e00008u, 0u});
    const auto direct_projected = project(direct.shape);
    check(direct.calls == t_key{0x2000u} && direct_projected &&
        direct_projected->key == t_key{1u, 1u, 2u, 3u, 1u, 0xffffffffu, 4u, 1u, 1u, 2u, 1u, 0u},
        "native external call and candidate continuation");
    const auto indirect = project(walk({0x0320f809u, 0u, 0x03e00008u, 0u}).shape);
    check(indirect && indirect->key == t_key{2u, 1u, 1u, 4u, 1u, 1u, 2u, 1u, 0u},
        "native indirect call continuation");
    const auto conditional = project(walk({0x04910003u, 0u, 0x03e00008u, 0u}).shape);
    check(conditional && conditional->key == t_key{1u, 1u, 3u, 3u, 1u, 0xffffffffu,
        2u, 1u, 1u, 4u, 1u, 1u, 2u, 1u, 0u}, "native conditional link shared continuation");
    const auto loop = project(walk({0x1000ffffu, 0u, 0x03e00008u, 0u}).shape);
    const auto back = project(walk({0x24420001u, 0x1000fffeu, 0u, 0x03e00008u, 0u}).shape);
    check(loop && loop->key == t_key{1u, 1u, 2u, 1u, 1u, 0u, 2u, 1u, 1u, 2u, 1u, 0u} &&
        back && back->key == t_key{0u, 0u, 1u, 0u, 0u, 1u, 1u, 1u, 2u, 1u, 1u, 0u,
            2u, 1u, 2u, 2u, 1u, 0u}, "native self-loop and back edge");
}

}

int main()
{
    check_native_walks();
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
