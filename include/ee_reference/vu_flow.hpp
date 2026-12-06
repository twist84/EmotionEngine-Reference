#pragma once

#include <ee_reference/vu_uploads.hpp>
#include <ee_reference/primary_constraints.hpp>

#include <utility>
#include <vector>

namespace ee_reference::analysis
{
struct s_vu_words
{
    std::uint32_t lower, upper;
};

enum class e_vu_transfer { none, direct, conditional, indirect };

constexpr e_vu_transfer vu_transfer(const s_vu_pair& pair)
{
    if (!pair.lower.instruction)
    {
        return e_vu_transfer::none;
    }
    const auto name = pair.lower.instruction->name;
    if (name == "b" || name == "bal")
    {
        return e_vu_transfer::direct;
    }
    if (name == "jr" || name == "jalr")
    {
        return e_vu_transfer::indirect;
    }
    if (name == "ibeq" || name == "ibne" || name == "ibltz" ||
        name == "ibgtz" || name == "iblez" || name == "ibgez")
    {
        return e_vu_transfer::conditional;
    }
    return e_vu_transfer::none;
}

constexpr bool vu_pair_recognized(const s_vu_pair& pair)
{
    return pair.upper.instruction != nullptr &&
        (pair.lower.instruction != nullptr || pair.lower.status == e_selector_status::literal);
}

enum class e_vu_boundary
{
    linear, branch, indirect, end, missing_pair, unknown_selector,
    complex_control, missing_delay, unknown_delay, complex_delay
};

constexpr std::string_view vu_boundary_name(e_vu_boundary value)
{
    switch (value)
    {
    case e_vu_boundary::linear: return "linear";
    case e_vu_boundary::branch: return "branch";
    case e_vu_boundary::indirect: return "indirect";
    case e_vu_boundary::end: return "end";
    case e_vu_boundary::missing_pair: return "missing_pair";
    case e_vu_boundary::unknown_selector: return "unknown_selector";
    case e_vu_boundary::complex_control: return "complex_control";
    case e_vu_boundary::missing_delay: return "missing_delay";
    case e_vu_boundary::unknown_delay: return "unknown_delay";
    case e_vu_boundary::complex_delay: return "complex_delay";
    }
    return "unknown";
}

struct s_vu_flow_node
{
    std::uint32_t pc;
    std::optional<s_vu_words> words;
    e_vu_boundary boundary;
    e_vu_transfer transfer = e_vu_transfer::none;
    bool end_bit = false;
    std::optional<std::uint32_t> delay_pc, direct_target, conditional_fallthrough;
    std::optional<s_vu_words> delay_words;
    // Ordinary-entry successors in the scoped model, not executed edges.
    std::vector<std::uint32_t> successors;
};

struct s_vu_flow
{
    e_vu_unit unit;
    std::uint32_t entry;
    std::vector<s_vu_flow_node> nodes;
};

enum class e_vu_flow_error { invalid_entry, node_limit, invalid_image };

constexpr std::uint32_t vu_memory_size(e_vu_unit unit)
{
    return unit == e_vu_unit::vu0 ? 4096u : 16384u;
}

// Worklist over ordinary entries. Delay pairs are observations attached
// to their owning node; they are not queued unless separately targeted.
// Stop at indirect targets, missing/unknown pairs, D/T control and
// branch/E combinations or complex delay pairs. No register simulation.
template<typename t_reader>
inline std::expected<s_vu_flow, e_vu_flow_error> inspect_vu_flow(
    e_vu_unit unit, std::uint32_t entry, t_reader read, std::size_t max_nodes = 2048)
{
    const auto size = vu_memory_size(unit);
    if (entry >= size || entry % 8u != 0)
    {
        return std::unexpected(e_vu_flow_error::invalid_entry);
    }
    s_vu_flow result{unit, entry, {}};
    std::vector<bool> queued(size / 8u);
    std::vector<std::uint32_t> work{entry};
    queued[entry / 8u] = true;
    for (std::size_t i = 0; i < work.size(); ++i)
    {
        if (result.nodes.size() >= max_nodes)
        {
            return std::unexpected(e_vu_flow_error::node_limit);
        }
        const auto pc = work[i];
        s_vu_flow_node node{};
        node.pc = pc;
        node.words = read(pc);
        node.boundary = e_vu_boundary::missing_pair;
        const auto next = (pc + 8u) & (size - 1u);
        const auto after = (pc + 16u) & (size - 1u);
        if (node.words)
        {
            const auto pair = decode_vu_pair(node.words->lower, node.words->upper);
            node.transfer = vu_transfer(pair);
            node.end_bit = (node.words->upper & 0x40000000u) != 0;
            if (node.transfer == e_vu_transfer::direct || node.transfer == e_vu_transfer::conditional)
            {
                node.direct_target = vu_branch_target(unit, pc, node.words->lower);
            }
            if (node.transfer == e_vu_transfer::conditional)
            {
                node.conditional_fallthrough = after;
            }
            if (node.end_bit || node.transfer != e_vu_transfer::none)
            {
                node.delay_pc = next;
                node.delay_words = read(next);
            }
            if (!vu_pair_recognized(pair))
            {
                node.boundary = e_vu_boundary::unknown_selector;
            }
            else if ((node.words->upper & 0x18000000u) != 0 ||
                     (node.end_bit && node.transfer != e_vu_transfer::none))
            {
                node.boundary = e_vu_boundary::complex_control;
            }
            else if (!node.delay_pc)
            {
                node.boundary = e_vu_boundary::linear;
                node.successors.push_back(next);
            }
            else if (!node.delay_words)
            {
                node.boundary = e_vu_boundary::missing_delay;
            }
            else
            {
                const auto delay = decode_vu_pair(node.delay_words->lower, node.delay_words->upper);
                if (!vu_pair_recognized(delay))
                {
                    node.boundary = e_vu_boundary::unknown_delay;
                }
                else if ((node.delay_words->upper & 0x58000000u) != 0 ||
                         vu_transfer(delay) != e_vu_transfer::none ||
                         (node.end_bit && delay.lower.instruction &&
                          specified_vu_e_delay(*delay.lower.instruction, true) == e_spec_constraint::outside))
                {
                    node.boundary = e_vu_boundary::complex_delay;
                }
                else if (node.end_bit)
                {
                    node.boundary = e_vu_boundary::end;
                }
                else if (node.transfer == e_vu_transfer::indirect)
                {
                    node.boundary = e_vu_boundary::indirect;
                }
                else
                {
                    node.boundary = e_vu_boundary::branch;
                    node.successors.push_back(*node.direct_target);
                    if (node.conditional_fallthrough &&
                        *node.conditional_fallthrough != *node.direct_target)
                    {
                        node.successors.push_back(*node.conditional_fallthrough);
                    }
                }
            }
        }
        for (const auto target : node.successors)
        {
            if (!queued[target / 8u])
            {
                queued[target / 8u] = true;
                work.push_back(target);
            }
        }
        result.nodes.push_back(std::move(node));
    }
    return result;
}

inline std::expected<s_vu_flow, e_vu_flow_error> inspect_vu_flow(
    const devices::s_mpg_image& image, std::uint32_t entry, std::size_t max_nodes = 2048)
{
    if (image.slots.size() != vu_memory_size(image.unit) / 8u)
    {
        return std::unexpected(e_vu_flow_error::invalid_image);
    }
    return inspect_vu_flow(image.unit, entry, [&](std::uint32_t pc) -> std::optional<s_vu_words>
    {
        const auto* word = image.at_pc(pc);
        if (!word)
        {
            return std::nullopt;
        }
        return s_vu_words{word->lower, word->upper};
    }, max_nodes);
}

inline std::expected<s_vu_flow, e_vu_flow_error> inspect_vu_bytes(
    std::span<const std::uint8_t> bytes, e_vu_unit unit, std::uint32_t base,
    std::uint32_t entry, std::size_t max_nodes = 2048)
{
    const auto size = vu_memory_size(unit);
    if (base >= size || base % 8u || bytes.size() % 8u || bytes.size() > size - base)
    {
        return std::unexpected(e_vu_flow_error::invalid_image);
    }
    return inspect_vu_flow(unit, entry, [&](std::uint32_t pc) -> std::optional<s_vu_words>
    {
        if (pc < base || pc - base >= bytes.size())
        {
            return std::nullopt;
        }
        const auto offset = pc - base;
        return s_vu_words{devices::detail::stream_u32(bytes, offset),
            devices::detail::stream_u32(bytes, offset + 4u)};
    }, max_nodes);
}
}
