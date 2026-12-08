#include "../src/function_comparison_outgoing.hpp"
#include "../src/function_comparison_walk.hpp"

#include <ee_reference/entry_audit.hpp>

#include <cstdlib>
#include <iostream>

namespace
{
using namespace comparison_outgoing;
using comparison_structure::t_key;
namespace a = ee_reference::analysis;
namespace elf = ee_reference::elf;

void check(bool condition, const char* label)
{
    if (!condition)
    {
        std::cerr << label << '\n';
        std::exit(1);
    }
}

void put(std::vector<std::uint8_t>& bytes, std::size_t offset, std::uint32_t value, unsigned size = 4u)
{
    for (unsigned i = 0u; i < size; ++i)
    {
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (8u * i));
    }
}

// Original synthetic ELF32 linked image with an executable file-backed segment.
// Two JALs in traversal order followed by an indirect return.
t_key calls_from_elf(std::uint32_t base, std::uint32_t first, std::uint32_t second)
{
    const t_key words{0x0c000000u | (first >> 2u), 0u, 0x0c000000u | (second >> 2u), 0u,
        0x03e00008u, 0u};
    std::vector<std::uint8_t> bytes(128u + words.size() * 4u);
    bytes[0] = 0x7fu;
    bytes[1] = 'E'; bytes[2] = 'L'; bytes[3] = 'F';
    bytes[4] = bytes[5] = bytes[6] = 1u;
    put(bytes, 16u, 2u, 2u); put(bytes, 18u, 8u, 2u); put(bytes, 20u, 1u);
    put(bytes, 24u, base); put(bytes, 28u, 52u); put(bytes, 36u, 0x00920000u);
    put(bytes, 40u, 52u, 2u); put(bytes, 42u, 32u, 2u); put(bytes, 44u, 1u, 2u);
    put(bytes, 52u, 1u); put(bytes, 56u, 128u); put(bytes, 60u, base);
    put(bytes, 68u, static_cast<std::uint32_t>(words.size() * 4u));
    put(bytes, 72u, static_cast<std::uint32_t>(words.size() * 4u));
    put(bytes, 76u, 5u); put(bytes, 80u, 4u);
    for (std::size_t i = 0u; i < words.size(); ++i)
    {
        put(bytes, 128u + i * 4u, words[i]);
    }
    const auto file = elf::c_file::open(bytes);
    check(file.has_value(), "synthetic linked ELF");
    const auto flow = a::inspect_ee_flow(base, [&](std::uint32_t pc) -> std::optional<std::uint32_t>
    {
        const auto mapped = a::map_executable(*file, pc, 4u);
        return mapped ? std::optional<std::uint32_t>{elf::detail::u32(mapped->bytes, 0u)} : std::nullopt;
    }, {}, 256u, a::e_ee_flow_policy::intraprocedural_candidates);
    check(flow.has_value(), "actual ELF walk");
    std::map<std::uint32_t, std::uint32_t> indices;
    for (std::size_t i = 0u; i < flow->nodes.size(); ++i)
    {
        indices.emplace(flow->nodes[i].pc, static_cast<std::uint32_t>(i));
    }
    t_key shape, raw, calls;
    std::vector<std::size_t> offsets;
    check(comparison_walk::serialize(*flow, indices, shape, raw, calls, offsets, true, false), "actual serializer");
    check(calls == t_key{first, second}, "ordered serialized call slots");
    return calls;
}
}

int main()
{
    const t_anchors anchors{{{0u, 0x2000u}, 0u}, {{0u, 0x3000u}, 1u},
        {{1u, 0x5000u}, 0u}, {{1u, 0x6000u}, 1u}};
    const auto a = calls_from_elf(0x1000u, 0x2000u, 0x3000u);
    const auto b = calls_from_elf(0x4000u, 0x5000u, 0x6000u);
    const auto swapped = calls_from_elf(0x1000u, 0x3000u, 0x2000u);
    std::vector<s_member> members{{0u, a}, {1u, b}, {0u, swapped}};
    s_budget budget{3u, 6u, 6u};
    const auto positive = partition(members, 2u, anchors, budget);
    check(positive && positive->status == e_status::resolved && positive->children.size() == 2u &&
        positive->children.at({0u, 1u}) == t_sequence{0u, 1u} &&
        positive->children.at({1u, 0u}) == t_sequence{2u}, "ordered unique child");
    check(full_unique(positive->children.at({0u, 1u}), members, 2u) &&
        !full_unique(positive->children.at({1u, 0u}), members, 2u), "complete coverage");
    check(budget.observations == 0u && budget.slots == 0u && budget.keys == 0u, "exact budget");
    for (auto limit : {s_budget{2u, 6u, 6u}, s_budget{3u, 5u, 6u}, s_budget{3u, 6u, 5u}})
    {
        check(!partition(members, 2u, anchors, limit), "one-less budget refusal");
    }
    auto observe = [&](e_status status)
    {
        s_budget remaining;
        const auto result = partition(members, 2u, anchors, remaining);
        check(result && result->status == status, "parent status");
        return *result;
    };
    members[2].calls = a;
    const auto duplicate = observe(e_status::resolved);
    check(!full_unique(duplicate.children.at({0u, 1u}), members, 2u), "same-image competitor");
    const t_key unknown{0x2000u, 0x7000u};
    members[2].calls = unknown;
    check(observe(e_status::unresolved).children.empty(), "unknown outsider blocks complete parent");
    for (unsigned i = 0u; i < 2u; ++i)
    {
        s_budget exact{3u, 6u, 6u}, short_key{3u, 6u, 5u};
        const auto result = partition(members, 2u, anchors, exact);
        check(result && result->status == e_status::unresolved && result->children.empty() &&
            exact.observations == 0u && exact.slots == 0u && exact.keys == 0u, "unresolved deterministic accounting");
        check(!partition(members, 2u, anchors, short_key) && short_key.keys == 5u &&
            short_key.slots == 6u && short_key.observations == 3u, "unresolved transactional refusal");
        std::swap(members.front(), members.back());
    }
    const t_key repeated_a{0x2000u, 0x2000u}, repeated_b{0x5000u, 0x5000u};
    members = {{0u, repeated_a}, {1u, repeated_b}, {0u, swapped}};
    const auto repeated = observe(e_status::resolved);
    check(repeated.children.at({0u, 0u}) == t_sequence{0u, 1u}, "repeat slots are not deduplicated");
    members = {{0u, a}, {0u, swapped}};
    observe(e_status::missing_image);
    members = {{0u, {}}, {1u, {}}, {0u, {}}};
    observe(e_status::no_calls);
    members = {{0u, a}, {1u, b}};
    observe(e_status::unambiguous);
    s_budget remaining;
    members.push_back({0u, {}});
    check(!partition(members, 2u, anchors, remaining), "mismatched slot counts");
    members[2] = {2u, a};
    check(!partition(members, 2u, anchors, remaining), "invalid image");
    check(!partition(members, 9u, anchors, remaining), "invalid image count");
    check(!full_unique(t_sequence{0u, 3u}, members, 2u), "invalid index");
    return 0;
}
