#pragma once

#include <ee_reference/discovery.hpp>
#include <ee_reference/analysis.hpp>

#include <map>
#include <set>
#include <utility>

namespace ee_reference::analysis
{
enum class e_ee_transfer { linear, jump, call, conditional, indirect, stop };

struct s_ee_transfer
{
    e_ee_transfer kind = e_ee_transfer::stop;
    bool likely = false, link = false;
    std::optional<std::uint32_t> target;
    std::optional<unsigned> source_register;
};

constexpr s_ee_transfer ee_transfer(std::uint32_t pc, std::uint32_t word)
{
    const auto decoded = decode_ee(word);
    if (decoded.status != e_selector_status::recognized || !decoded.instruction)
    {
        return {};
    }
    const auto name = decoded.instruction->name;
    const auto op = word >> 26;
    if (op == 2 || op == 3)
    {
        return {op == 2 ? e_ee_transfer::jump : e_ee_transfer::call, false,
            op == 3, ee_jump_target(pc, word), {}};
    }
    if (name == "jr" || name == "jalr")
    {
        // Exclude reserved operand fields; do not infer return semantics.
        if ((word & 0x001f07c0u) != 0 ||
            (name == "jr" && (word & 0x0000f800u) != 0))
        {
            return {};
        }
        return {e_ee_transfer::indirect, false,
            name == "jalr" && ((word >> 11) & 31u) != 0, {}, (word >> 21) & 31u};
    }
    if ((op >= 4 && op <= 7) || (op >= 20 && op <= 23))
    {
        if ((op == 6 || op == 7 || op == 22 || op == 23) &&
            (word & 0x001f0000u) != 0)
        {
            return {};
        }
        return {e_ee_transfer::conditional, op >= 20, false, ee_branch_target(pc, word), {}};
    }
    if (op == 1)
    {
        const auto rt = (word >> 16) & 31u;
        if (rt <= 3 || (rt >= 16 && rt <= 19))
        {
            return {e_ee_transfer::conditional, (rt & 2u) != 0, rt >= 16,
                ee_branch_target(pc, word), {}};
        }
    }
    if (name == "bc0f" || name == "bc0t" || name == "bc0fl" || name == "bc0tl" ||
        name == "bc1f" || name == "bc1t" || name == "bc1fl" || name == "bc1tl" ||
        name == "bc2f" || name == "bc2t" || name == "bc2fl" || name == "bc2tl")
    {
        return {e_ee_transfer::conditional, (word & 0x00020000u) != 0, false,
            ee_branch_target(pc, word), {}};
    }
    const auto effects = decoded.instruction->effect_hints;
    if (effects.find("exception") != std::string_view::npos ||
        effects.find("trap") != std::string_view::npos ||
        effects.find("delay_slot") != std::string_view::npos ||
        name == "eret" || name == "syscall" || name == "break" ||
        name == "tlbwi" || name == "tlbwr" || name == "mtc0")
    {
        return {};
    }
    return {e_ee_transfer::linear, false, false, {}, {}};
}

enum class e_ee_edge { linear, taken, not_taken, call_target, call_return_candidate };
enum class e_ee_flow_policy { direct_edges, intraprocedural_candidates, intraprocedural_annulled_candidates };

constexpr bool ee_flow_call_candidates(e_ee_flow_policy policy)
{
    return policy == e_ee_flow_policy::intraprocedural_candidates ||
        policy == e_ee_flow_policy::intraprocedural_annulled_candidates;
}

// Only the directly reviewed scalar forms. BLTZALL has contradictory
// manual prose; COP branch rules remain outside this opt-in refinement.
constexpr bool ee_reviewed_annulled_path(std::uint32_t pc, std::uint32_t word)
{
    const auto transfer = ee_transfer(pc, word);
    if (transfer.kind != e_ee_transfer::conditional || !transfer.likely || pc > 0xfffffff7u)
    {
        return false;
    }
    const auto op = word >> 26u;
    const auto rs = (word >> 21u) & 31u;
    const auto rt = (word >> 16u) & 31u;
    // Do not add a candidate if the false condition is statically impossible.
    if (op == 20u)
    {
        return rs != rt;
    }
    if (op == 21u || op == 23u)
    {
        return true;
    }
    if (op == 22u)
    {
        return rs != 0u;
    }
    return op == 1u && (rt == 2u || (rt == 3u && rs != 0u) ||
        (rt == 19u && rs != 0u && rs != 31u));
}

constexpr bool traversed_ee_edge(e_ee_edge edge, e_ee_flow_policy policy)
{
    return !ee_flow_call_candidates(policy) || edge != e_ee_edge::call_target;
}
enum class e_ee_boundary { linear, transfer, indirect, stop, missing, missing_delay, complex_delay };

struct s_ee_edge
{
    std::uint32_t target;
    e_ee_edge kind;
    bool executes_delay;
};

struct s_ee_flow_node
{
    std::uint32_t pc = 0;
    std::optional<std::uint32_t> word;
    s_ee_transfer transfer;
    e_ee_boundary boundary = e_ee_boundary::missing;
    std::optional<std::uint32_t> delay_pc, delay_word;
    std::vector<s_ee_edge> successors;
    // Not a traversed edge. Only low-word evidence from the observed
    // unique linear predecessor chain in this bounded graph.
    std::optional<std::uint32_t> indirect_candidate, defining_pc;
    std::optional<bool> indirect_executable_mapping;
};

struct s_ee_flow
{
    std::uint32_t entry;
    std::optional<std::uint32_t> gp_seed;
    std::vector<s_ee_flow_node> nodes;
};

enum class e_ee_flow_error { invalid_entry, node_limit, mapping_limit, unsupported_file };

// Default: traverse direct edges without a guessed return edge.
// Opt-in: retain call targets as nontraversed observations and follow
// explicitly provisional return continuations. Neither proves ownership.
// Exceptions and complex delay slots stop exploration by default.
// Annulled-candidate policy retains a reviewed scalar false path while
// preserving the unresolved taken-slot boundary and existing call policy.
template<typename t_reader>
inline std::expected<s_ee_flow, e_ee_flow_error> inspect_ee_flow(
    std::uint32_t entry, t_reader read, std::optional<std::uint32_t> gp = {},
    std::size_t max_nodes = 65536,
    e_ee_flow_policy policy = e_ee_flow_policy::direct_edges)
{
    if (entry % 4u != 0)
    {
        return std::unexpected(e_ee_flow_error::invalid_entry);
    }
    s_ee_flow result{entry, gp, {}};
    std::vector<std::uint32_t> work{entry};
    std::map<std::uint32_t, std::size_t> indices{{entry, 0}};
    for (std::size_t i = 0; i < work.size(); ++i)
    {
        if (i >= max_nodes)
        {
            return std::unexpected(e_ee_flow_error::node_limit);
        }
        s_ee_flow_node node{};
        node.pc = work[i];
        node.word = read(node.pc);
        if (node.word)
        {
            node.transfer = ee_transfer(node.pc, *node.word);
            const auto& transfer = node.transfer;
            if (transfer.kind == e_ee_transfer::linear)
            {
                node.boundary = e_ee_boundary::linear;
                node.successors.push_back({node.pc + 4u, e_ee_edge::linear, false});
            }
            else if (transfer.kind == e_ee_transfer::stop)
            {
                node.boundary = e_ee_boundary::stop;
            }
            else
            {
                node.delay_pc = node.pc + 4u;
                node.delay_word = read(*node.delay_pc);
                if (!node.delay_word)
                {
                    node.boundary = e_ee_boundary::missing_delay;
                }
                else if (ee_transfer(*node.delay_pc, *node.delay_word).kind != e_ee_transfer::linear)
                {
                    node.boundary = e_ee_boundary::complex_delay;
                }
                else
                {
                    node.boundary = transfer.kind == e_ee_transfer::indirect ?
                        e_ee_boundary::indirect : e_ee_boundary::transfer;
                    if (transfer.target)
                    {
                        node.successors.push_back({*transfer.target,
                            transfer.link ? e_ee_edge::call_target : e_ee_edge::taken, true});
                    }
                    if (transfer.kind == e_ee_transfer::conditional)
                    {
                        node.successors.push_back({node.pc + 8u, e_ee_edge::not_taken, !transfer.likely});
                    }
                    // Conditional links also retain their distinct
                    // not-taken path, including likely annulment.
                    // Refuse an undefined aliased JALR continuation
                    // and a REGIMM link using RA as its source.
                    if (ee_flow_call_candidates(policy) && transfer.link)
                    {
                        const auto rs = (*node.word >> 21u) & 31u;
                        const auto rd = (*node.word >> 11u) & 31u;
                        const bool undefined_link =
                            (transfer.kind == e_ee_transfer::indirect && rs == rd) ||
                            (transfer.kind == e_ee_transfer::conditional && rs == 31u);
                        if (!undefined_link)
                        {
                            node.successors.push_back({node.pc + 8u, e_ee_edge::call_return_candidate, true});
                        }
                    }
                }
            }
            if (policy == e_ee_flow_policy::intraprocedural_annulled_candidates &&
                (node.boundary == e_ee_boundary::missing_delay || node.boundary == e_ee_boundary::complex_delay) &&
                ee_reviewed_annulled_path(node.pc, *node.word))
            {
                node.successors.push_back({node.pc + 8u, e_ee_edge::not_taken, false});
            }
        }
        for (const auto& edge : node.successors)
        {
            if (!traversed_ee_edge(edge.kind, policy))
            {
                continue;
            }
            if (!indices.contains(edge.target))
            {
                if (work.size() >= max_nodes)
                {
                    return std::unexpected(e_ee_flow_error::node_limit);
                }
                indices.emplace(edge.target, work.size());
                work.push_back(edge.target);
            }
        }
        result.nodes.push_back(std::move(node));
    }

    // Recover local constants only along unique ordinary linear incoming
    // edges. Ignore all state carried over branches/calls and delay slots.
    struct s_predecessor { std::size_t count = 0, index = 0; bool linear = false; };
    std::vector<s_predecessor> predecessors(result.nodes.size());
    for (std::size_t i = 0; i < result.nodes.size(); ++i)
    {
        for (const auto& edge : result.nodes[i].successors)
        {
            if (!traversed_ee_edge(edge.kind, policy))
            {
                continue;
            }
            auto& p = predecessors[indices.at(edge.target)];
            ++p.count;
            p.index = i;
            p.linear = edge.kind == e_ee_edge::linear;
        }
    }
    for (std::size_t i = 0; i < result.nodes.size(); ++i)
    {
        auto& node = result.nodes[i];
        if (!node.transfer.source_register)
        {
            continue;
        }
        std::vector<std::size_t> chain;
        auto current = i;
        for (; current != 0 && chain.size() < 64;)
        {
            const auto& p = predecessors[current];
            if (p.count != 1 || !p.linear || p.index == i)
            {
                break;
            }
            chain.push_back(p.index);
            current = p.index;
        }
        // No GP seed at a join, loop-back to entry, or arbitrary block.
        c_address_block block(current == 0 && predecessors[0].count == 0 ? gp : std::nullopt);
        for (auto j = chain.rbegin(); j != chain.rend(); ++j)
        {
            const auto& previous = result.nodes[*j];
            block.step(*previous.word, previous.pc);
        }
        if (!block.stopped())
        {
            const auto value = block.constant(*node.transfer.source_register);
            if (value && value->low_word % 4u == 0)
            {
                node.indirect_candidate = value->low_word;
                if (value->origin)
                {
                    node.defining_pc = static_cast<std::uint32_t>(*value->origin);
                }
            }
        }
    }
    return result;
}

inline std::expected<s_ee_flow, e_ee_flow_error> inspect_ee_elf_flow(
    const elf::c_file& file, std::uint32_t entry, std::optional<std::uint32_t> gp = {},
    std::size_t max_nodes = 65536, std::size_t max_mapping_work = 16000000,
    e_ee_flow_policy policy = e_ee_flow_policy::direct_edges)
{
    if (file.header().kind() != elf::e_file_kind::executable)
    {
        return std::unexpected(e_ee_flow_error::unsupported_file);
    }
    bool exhausted = false;
    const auto cost = std::size_t{file.header().phnum};
    auto result = inspect_ee_flow(entry, [&](std::uint32_t pc) -> std::optional<std::uint32_t>
    {
        if (max_mapping_work < cost)
        {
            exhausted = true;
            return std::nullopt;
        }
        max_mapping_work -= cost;
        const auto mapping = map_executable(file, pc, 4);
        return mapping ? std::optional<std::uint32_t>{elf::detail::u32(mapping->bytes, 0)} : std::nullopt;
    }, gp, max_nodes, policy);
    if (exhausted)
    {
        return std::unexpected(e_ee_flow_error::mapping_limit);
    }
    if (result)
    {
        for (auto& node : result->nodes)
        {
            if (!node.indirect_candidate)
            {
                continue;
            }
            if (max_mapping_work < cost)
            {
                return std::unexpected(e_ee_flow_error::mapping_limit);
            }
            max_mapping_work -= cost;
            node.indirect_executable_mapping =
                map_executable(file, *node.indirect_candidate, 4).has_value();
        }
    }
    return result;
}

// PS2SDK startup convention, not architectural SYSCALL semantics. These
// observations never add a traversed edge or establish a successful return.
struct s_ee_startup_syscall_observation
{
    std::uint32_t setup_pc, syscall_pc, number, continuation_pc;
    std::optional<bool> continuation_executable_mapping;
};

constexpr std::optional<std::uint32_t> ee_startup_syscall_number(
    std::uint32_t setup, std::uint32_t syscall)
{
    if (syscall != 0x0000000cu)
    {
        return {};
    }
    switch (setup)
    {
        case 0x2403003cu: return 60u;
        case 0x2403003du: return 61u;
        case 0x24030064u: return 100u;
        default: return {};
    }
}

// Inspect a graph returned by inspect_ee_flow, not arbitrary adjacent bytes.
// Count even nontraversed incoming call targets and reject known slot contexts.
// The uniqueness assertion is local to this bounded graph, not the program.
inline std::vector<s_ee_startup_syscall_observation> observe_ee_startup_syscalls(
    const s_ee_flow& flow)
{
    struct s_incoming
    {
        const s_ee_flow_node* source = nullptr;
        bool unique_linear = false;
    };
    std::map<std::uint32_t, s_incoming> incoming;
    std::set<std::uint32_t> slots;
    for (const auto& node : flow.nodes)
    {
        if (node.delay_pc)
        {
            slots.insert(*node.delay_pc);
        }
        for (const auto& edge : node.successors)
        {
            const auto [it, inserted] = incoming.try_emplace(edge.target,
                s_incoming{&node, edge.kind == e_ee_edge::linear && !edge.executes_delay});
            if (!inserted)
            {
                it->second.unique_linear = false;
            }
        }
    }
    std::vector<s_ee_startup_syscall_observation> result;
    for (const auto& node : flow.nodes)
    {
        if (node.pc == flow.entry || node.pc < 4u || node.pc > 0xfffffffbu ||
            node.pc % 4u != 0u || node.word != 0x0000000cu ||
            node.boundary != e_ee_boundary::stop || !node.successors.empty() ||
            slots.contains(node.pc))
        {
            continue;
        }
        const auto it = incoming.find(node.pc);
        if (it == incoming.end() || !it->second.unique_linear)
        {
            continue;
        }
        const auto& previous = *it->second.source;
        if (previous.pc != node.pc - 4u || !previous.word ||
            previous.boundary != e_ee_boundary::linear || slots.contains(previous.pc))
        {
            continue;
        }
        const auto number = ee_startup_syscall_number(*previous.word, *node.word);
        if (number)
        {
            result.push_back({previous.pc, node.pc, *number, node.pc + 4u, {}});
        }
    }
    return result;
}

// Recheck the observed pair against the file and separately qualify the
// continuation's unique file-backed executable mapping. No read is traversed.
inline std::expected<std::vector<s_ee_startup_syscall_observation>, e_ee_flow_error>
observe_ee_elf_startup_syscalls(const elf::c_file& file, const s_ee_flow& flow,
    std::size_t max_mapping_work = 16000000)
{
    if (file.header().kind() != elf::e_file_kind::executable)
    {
        return std::unexpected(e_ee_flow_error::unsupported_file);
    }
    std::vector<s_ee_startup_syscall_observation> result;
    const auto cost = std::size_t{file.header().phnum};
    for (auto observation : observe_ee_startup_syscalls(flow))
    {
        if (cost > max_mapping_work / 3u)
        {
            return std::unexpected(e_ee_flow_error::mapping_limit);
        }
        max_mapping_work -= cost * 3u;
        const auto setup = map_executable(file, observation.setup_pc, 4);
        const auto syscall = map_executable(file, observation.syscall_pc, 4);
        if (!setup || !syscall || ee_startup_syscall_number(elf::detail::u32(setup->bytes, 0),
            elf::detail::u32(syscall->bytes, 0)) != observation.number)
        {
            continue;
        }
        observation.continuation_executable_mapping =
            map_executable(file, observation.continuation_pc, 4).has_value();
        result.push_back(observation);
    }
    return result;
}
}
