#pragma once

#include <ee_reference/ee_flow.hpp>

#include <compare>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <ostream>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace comparison_addresses
{
namespace a = ee_reference::analysis;
namespace elf = ee_reference::elf;
using t_key = std::vector<std::uint32_t>;
struct s_key
{
    t_key shape, references;
    auto operator<=>(const s_key&) const = default;
};
struct s_member
{
    std::size_t image;
    std::uint32_t entry;
    std::size_t pairs;
};
using t_groups = std::map<s_key, std::vector<s_member>>;
using t_strings = std::map<std::string, std::uint32_t>;
using t_cache = std::map<std::uint32_t, std::optional<std::uint32_t>>;

// Linked byte evidence only: no relocation or runtime pointer proof.
inline std::optional<std::uint32_t> string_id(const elf::c_file& file, std::uint32_t address,
    t_strings& strings, t_cache& cache, std::size_t& budget, bool& exhausted)
{
    if (const auto found = cache.find(address); found != cache.end())
    {
        return found->second;
    }
    const auto cost = std::size_t{file.header().phnum} + 128u;
    if (budget < cost)
    {
        exhausted = true;
        return {};
    }
    budget -= cost;
    std::optional<std::uint32_t> id;
    const auto mapped = a::map_file_backed_words(file, address, 128u);
    if (mapped)
    {
        std::string name;
        std::size_t letters = 0u;
        for (const auto byte : mapped->bytes)
        {
            if (byte == 0u)
            {
                if (name.size() >= 8u && letters >= 4u)
                {
                    const auto result = strings.try_emplace(name, static_cast<std::uint32_t>(strings.size()));
                    id = result.first->second;
                }
                break;
            }
            if (byte < 32u || byte > 126u)
            {
                break;
            }
            letters += (byte >= 'A' && byte <= 'Z') || (byte >= 'a' && byte <= 'z') ? 1u : 0u;
            name.push_back(static_cast<char>(byte));
        }
    }
    cache.emplace(address, id);
    return id;
}

inline bool collect(const elf::c_file& file, const a::s_ee_flow& flow,
    const std::map<std::uint32_t, std::uint32_t>& indices, const t_key& shape,
    const std::vector<std::size_t>& offsets, std::size_t image, t_strings& strings,
    t_cache& cache, std::size_t& mapping_budget, std::size_t& key_budget, t_groups& groups)
{
    std::vector<std::size_t> incoming(flow.nodes.size());
    std::set<std::uint32_t> delay_pcs;
    for (const auto& node : flow.nodes)
    {
        if (node.delay_pc)
        {
            delay_pcs.insert(*node.delay_pc);
        }
        for (const auto& edge : node.successors)
        {
            const auto found = indices.find(edge.target);
            if (found != indices.end())
            {
                ++incoming[found->second];
            }
        }
    }
    s_key key;
    bool exhausted = false;
    for (std::size_t i = 0u; i < flow.nodes.size(); ++i)
    {
        const auto& high = flow.nodes[i];
        const auto hi = *high.word;
        const auto reg = (hi >> 16u) & 31u;
        if ((hi & 0xffe00000u) != 0x3c000000u || reg == 0u || high.pc > 0xfffffffbu ||
            high.boundary != a::e_ee_boundary::linear || high.successors.size() != 1u ||
            high.successors[0].kind != a::e_ee_edge::linear || high.successors[0].target != high.pc + 4u)
        {
            continue;
        }
        const auto found = indices.find(high.pc + 4u);
        if (found == indices.end() || incoming[found->second] != 1u)
        {
            continue;
        }
        const auto j = found->second;
        const auto& low = flow.nodes[j];
        const auto lo = *low.word;
        const auto op = lo >> 26u;
        if (low.pc == flow.entry || low.boundary != a::e_ee_boundary::linear ||
            delay_pcs.contains(high.pc) || delay_pcs.contains(low.pc) ||
            (op != 9u && op != 13u) || ((lo >> 21u) & 31u) != reg || ((lo >> 16u) & 31u) != reg)
        {
            continue;
        }
        const auto imm = lo & 0xffffu;
        const auto address = ((hi & 0xffffu) << 16u) +
            (op == 9u && (imm & 0x8000u) ? imm | 0xffff0000u : imm);
        const auto id = string_id(file, address, strings, cache, mapping_budget, exhausted);
        if (exhausted)
        {
            return false;
        }
        if (!id)
        {
            continue;
        }
        if (key.references.empty())
        {
            key.shape = shape;
        }
        key.shape[offsets[i]] &= 0xffff0000u;
        key.shape[offsets[j]] &= 0xffff0000u;
        key.references.push_back(static_cast<std::uint32_t>(i));
        key.references.push_back(static_cast<std::uint32_t>(j));
        key.references.push_back(*id);
    }
    if (!key.references.empty())
    {
        if (key.shape.size() > key_budget || key.references.size() > key_budget - key.shape.size())
        {
            return false;
        }
        key_budget -= key.shape.size() + key.references.size();
        const auto pairs = key.references.size() / 3u;
        groups[std::move(key)].push_back({image, flow.entry, pairs});
    }
    return true;
}

inline void write(std::ostream& out, const t_groups& groups, std::size_t strings)
{
    out << ",\"addresses\":{\"distinct_text_values\":" << strings << ",\"groups\":[";
    bool first = true;
    for (const auto& [key, members] : groups)
    {
        (void)key;
        std::set<std::size_t> images;
        for (const auto& member : members)
        {
            images.insert(member.image);
        }
        if (images.size() < 2u)
        {
            continue;
        }
        out << (first ? "" : ",") << "{\"images\":" << images.size() << ",\"unique\":"
            << (images.size() == members.size() ? "true" : "false") << ",\"pairs\":"
            << members.front().pairs << ",\"members\":[";
        first = false;
        bool first_member = true;
        for (const auto& member : members)
        {
            out << (first_member ? "" : ",") << "{\"image\":" << member.image << ",\"entry\":" << member.entry << '}';
            first_member = false;
        }
        out << "]}";
    }
    out << "]}";
}
}
