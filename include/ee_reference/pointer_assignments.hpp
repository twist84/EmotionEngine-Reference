#pragma once

#include <ee_reference/loaded_transfers.hpp>

#include <algorithm>
#include <map>

namespace ee_reference::analysis
{
struct s_store_constant
{
    std::uint32_t value;
    std::vector<std::uint32_t> definition_pcs;
};

// Bounded lexical low-word evaluation before a selected store. No GP,
// reaching-definition, dominance or delay-slot execution assumption.
inline std::optional<s_store_constant> inspect_store_constant(
    std::span<const std::uint8_t> code, std::uint32_t base, std::size_t index, unsigned reg)
{
    if (base % 4u != 0 || code.size() % 4u != 0 ||
        code.size() > 0x100000000ULL - base || index >= code.size() / 4u || reg >= 32u)
    {
        return {};
    }
    struct s_operation
    {
        unsigned op;
        std::uint32_t immediate;
    };
    std::vector<s_operation> operations;
    s_store_constant result{0, {}};
    for (std::size_t i = index, count = 0;; ++count)
    {
        if (reg == 0)
        {
            for (auto operation = operations.rbegin(); operation != operations.rend(); ++operation)
            {
                if (operation->op == 13u)
                {
                    result.value |= operation->immediate;
                }
                else
                {
                    result.value += operation->immediate;
                }
            }
            std::reverse(result.definition_pcs.begin(), result.definition_pcs.end());
            return result;
        }
        if (i == 0 || count == 16u)
        {
            break;
        }
        --i;
        const auto word = elf::detail::u32(code, i * 4u);
        const auto pc = base + static_cast<std::uint32_t>(i * 4u);
        if (ee_transfer(pc, word).kind != e_ee_transfer::linear)
        {
            break;
        }
        const auto op = word >> 26;
        const auto rs = (word >> 21) & 31u;
        const auto rt = (word >> 16) & 31u;
        const auto rd = (word >> 11) & 31u;
        if (word == 0 || op == 43u || op == 63u)
        {
            continue;
        }
        if ((op >= 8u && op <= 15u) || op == 25u || op == 35u || op == 55u)
        {
            if (rt != reg)
            {
                continue;
            }
            if (op == 15u && rs == 0)
            {
                operations.push_back({13u, (word & 0xffffu) << 16});
                result.definition_pcs.push_back(pc);
                reg = 0;
                continue;
            }
            if (op == 9u || op == 25u || op == 13u)
            {
                operations.push_back({op, op == 13u ? word & 0xffffu :
                    static_cast<std::uint32_t>(static_cast<std::int16_t>(word & 0xffffu))});
                result.definition_pcs.push_back(pc);
                reg = rs;
                continue;
            }
            break;
        }
        if (op == 0 && (word & 0x7c0u) == 0 &&
            ((word & 63u) == 33u || (word & 63u) == 37u || (word & 63u) == 45u))
        {
            if (rd != reg)
            {
                continue;
            }
            if (rs == 0 || rt == 0)
            {
                result.definition_pcs.push_back(pc);
                reg = rs == 0 ? rt : rs;
                continue;
            }
        }
        break;
    }
    return {};
}

struct s_writable_slot
{
    std::size_t program;
    std::optional<std::uint64_t> file_offset;
    std::optional<std::uint32_t> linked_raw;
};

// Unique writable memory mapping, including zero-fill storage. Do not
// fabricate file bytes or a linked value for a partially backed word.
inline std::optional<s_writable_slot> map_writable_slot(const elf::c_file& file, std::uint32_t address)
{
    const std::uint64_t begin = address, end = begin + 4u;
    if (file.header().kind() != elf::e_file_kind::executable || address % 4u != 0)
    {
        return {};
    }
    std::optional<std::size_t> selected;
    for (unsigned i = 0; i < file.header().phnum; ++i)
    {
        const auto program = *file.program(i);
        if (program.type != elf::pt_load || program.memsz == 0)
        {
            continue;
        }
        const std::uint64_t start = program.vaddr, stop = start + program.memsz;
        if (stop > 0x100000000ULL)
        {
            return {};
        }
        if (start < end && begin < stop)
        {
            if (selected || begin < start || end > stop)
            {
                return {};
            }
            selected = i;
        }
    }
    if (!selected)
    {
        return {};
    }
    const auto program = *file.program(*selected);
    if ((program.flags & 2u) == 0)
    {
        return {};
    }
    s_writable_slot result{*selected, {}, {}};
    if (end <= std::uint64_t{program.vaddr} + program.filesz)
    {
        const auto delta = static_cast<std::size_t>(begin - program.vaddr);
        result.file_offset = std::uint64_t{program.offset} + delta;
        result.linked_raw = elf::detail::u32(*file.program_bytes(*selected), delta);
    }
    return result;
}

struct s_pointer_consumer
{
    std::uint32_t jump_pc, jump_word, load_pc, load_word, address;
    unsigned source_register;
    s_store_constant base;
    std::vector<std::uint32_t> copy_pcs;
    bool legacy;
};

// Find a lexical LW definition of the sampled JR/JALR source. Resolve
// the load base independently, without reading or assuming a memory value.
inline std::optional<s_pointer_consumer> inspect_pointer_consumer(
    std::span<const std::uint8_t> code, std::uint32_t base, std::size_t index)
{
    if (base % 4u != 0 || code.size() % 4u != 0 ||
        code.size() > 0x100000000ULL - base || code.size() / 4u < 3u ||
        index == 0 || index >= code.size() / 4u - 1u)
    {
        return {};
    }
    const auto word_at = [&](std::size_t i) { return elf::detail::u32(code, i * 4u); };
    const auto pc_at = [&](std::size_t i) { return base + static_cast<std::uint32_t>(i * 4u); };
    const auto jump = word_at(index);
    const auto transfer = ee_transfer(pc_at(index), jump);
    if (transfer.kind != e_ee_transfer::indirect || !transfer.source_register ||
        *transfer.source_register == 0 || *transfer.source_register == 31 ||
        (transfer.link && ((jump >> 11) & 31u) == *transfer.source_register) ||
        ee_transfer(pc_at(index + 1u), word_at(index + 1u)).kind != e_ee_transfer::linear)
    {
        return {};
    }
    auto reg = *transfer.source_register;
    std::vector<std::uint32_t> copies;
    for (std::size_t i = index, count = 0; i != 0 && count < 16u; ++count)
    {
        --i;
        const auto word = word_at(i);
        const auto pc = pc_at(i);
        if (ee_transfer(pc, word).kind != e_ee_transfer::linear)
        {
            break;
        }
        const auto op = word >> 26;
        const auto rs = (word >> 21) & 31u;
        const auto rt = (word >> 16) & 31u;
        const auto rd = (word >> 11) & 31u;
        if (word == 0 || op == 43u || op == 63u)
        {
            continue;
        }
        if ((op >= 8u && op <= 15u) || op == 25u || op == 35u || op == 55u)
        {
            if (rt != reg)
            {
                continue;
            }
            if (op == 35u)
            {
                auto load_base = inspect_store_constant(code, base, i, rs);
                if (!load_base)
                {
                    break;
                }
                const auto address = load_base->value +
                    static_cast<std::uint32_t>(static_cast<std::int16_t>(word & 0xffffu));
                std::reverse(copies.begin(), copies.end());
                return s_pointer_consumer{pc_at(index), jump, pc, word, address,
                    *transfer.source_register, std::move(*load_base), std::move(copies), false};
            }
            if ((op == 9u || op == 25u || op == 13u) && (word & 0xffffu) == 0 && rs != 0)
            {
                copies.push_back(pc);
                reg = rs;
                continue;
            }
            break;
        }
        if (op == 0 && (word & 0x7c0u) == 0 &&
            ((word & 63u) == 33u || (word & 63u) == 37u || (word & 63u) == 45u))
        {
            if (rd != reg)
            {
                continue;
            }
            if ((rs == 0) != (rt == 0))
            {
                copies.push_back(pc);
                reg = rs == 0 ? rt : rs;
                continue;
            }
        }
        break;
    }
    return {};
}

struct s_pointer_assignment
{
    std::uint32_t pc, word;
    s_store_constant base;
    std::optional<s_store_constant> value;
    bool executable_candidate;
    std::optional<std::uint32_t> target_word;
};

struct s_pointer_assignment_slot
{
    std::uint32_t address;
    s_writable_slot mapping;
    std::vector<std::uint32_t> jump_pcs;
    std::vector<s_pointer_assignment> stores;
    std::set<std::uint32_t> distinct_values;
    std::size_t unknown_values = 0;
    std::vector<s_pointer_consumer> consumers;
};

struct s_pointer_assignments
{
    std::vector<s_pointer_assignment_slot> slots;
    std::size_t words_examined = 0, sections_rejected = 0, known_bases = 0;
    std::size_t stores = 0, indirect_slots = 0, nonwritable_indirect_slots = 0;
    std::size_t legacy_indirect_slots = 0, bounded_consumers = 0, additional_consumers = 0;
};

// Only exact absolute SW destinations are considered. Keep every observed
// store to a writable indirect-load slot; separately retain other slots
// with an executable-valued assignment, including their conflicting or
// unknown stores. This is registration-like evidence, never execution.
inline std::expected<s_pointer_assignments, e_discovery_error> scan_pointer_assignments(
    const elf::c_file& file, s_discovery_limits limits = {})
{
    const auto indirect = scan_indirect_evidence(file);
    if (!indirect)
    {
        return std::unexpected(indirect.error());
    }
    s_pointer_assignments result;
    std::map<std::uint32_t, s_pointer_assignment_slot> slots;
    std::set<std::uint32_t> seen, seen_consumers;
    std::set<std::pair<std::uint32_t, std::uint32_t>> legacy_consumers;
    auto budget = limits.mapping_work;
    const auto charge = [&]()
    {
        const auto cost = std::size_t{file.header().phnum};
        if (cost > budget)
        {
            return false;
        }
        budget -= cost;
        return true;
    };
    for (const auto& load : indirect->loads)
    {
        if (!charge())
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        const auto address = load.slot.address;
        const auto mapping = map_writable_slot(file, address);
        if (!mapping)
        {
            ++result.nonwritable_indirect_slots;
            continue;
        }
        if (!slots.contains(address) && slots.size() >= limits.entries)
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        auto& slot = slots.try_emplace(address,
            s_pointer_assignment_slot{address, *mapping, {}, {}, {}, 0, {}}).first->second;
        slot.jump_pcs.push_back(load.jump_pc);
        legacy_consumers.emplace(address, load.jump_pc);
    }
    result.legacy_indirect_slots = slots.size();
    for (unsigned i = 0; i < file.header().shnum; ++i)
    {
        const auto section = *file.section(i);
        if (section.type != 1u || (section.flags & 6u) != 6u || section.size == 0)
        {
            continue;
        }
        if (!charge())
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        const auto code = map_executable(file, section.addr, section.size);
        if (!code || code->file_offset != section.offset)
        {
            ++result.sections_rejected;
            continue;
        }
        const auto words = code->bytes.size() / 4u;
        if (words > limits.words - result.words_examined)
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        result.words_examined += words;
        for (std::size_t w = 0; w < words; ++w)
        {
            const auto word = elf::detail::u32(code->bytes, w * 4u);
            if ((word >> 26) == 0 && ((word & 63u) == 8u || (word & 63u) == 9u))
            {
                auto consumer = inspect_pointer_consumer(code->bytes, section.addr, w);
                if (consumer)
                {
                    if (!charge())
                    {
                        return std::unexpected(e_discovery_error::work_limit);
                    }
                    const auto mapping = map_writable_slot(file, consumer->address);
                    if (mapping && seen_consumers.insert(consumer->jump_pc).second)
                    {
                        if (result.bounded_consumers >= limits.entries ||
                            (!slots.contains(consumer->address) && slots.size() >= limits.entries))
                        {
                            return std::unexpected(e_discovery_error::work_limit);
                        }
                        consumer->legacy = legacy_consumers.contains({consumer->address, consumer->jump_pc});
                        ++result.bounded_consumers;
                        result.additional_consumers += !consumer->legacy;
                        const auto address = consumer->address;
                        auto& slot = slots.try_emplace(address,
                            s_pointer_assignment_slot{address, *mapping, {}, {}, {}, 0, {}}).first->second;
                        if (!consumer->legacy)
                        {
                            slot.jump_pcs.push_back(consumer->jump_pc);
                        }
                        slot.consumers.push_back(std::move(*consumer));
                    }
                }
            }
            if ((word >> 26) != 43u)
            {
                continue;
            }
            auto address_base = inspect_store_constant(code->bytes, section.addr, w, (word >> 21) & 31u);
            if (!address_base)
            {
                continue;
            }
            ++result.known_bases;
            const auto address = address_base->value +
                static_cast<std::uint32_t>(static_cast<std::int16_t>(word & 0xffffu));
            if (!charge())
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
            const auto mapping = map_writable_slot(file, address);
            if (!mapping)
            {
                continue;
            }
            const auto pc = section.addr + static_cast<std::uint32_t>(w * 4u);
            if (!seen.insert(pc).second)
            {
                continue;
            }
            if (result.stores >= limits.entries ||
                (!slots.contains(address) && slots.size() >= limits.entries))
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
            auto value = inspect_store_constant(code->bytes, section.addr, w, (word >> 16) & 31u);
            std::optional<std::uint32_t> target_word;
            if (value)
            {
                if (!charge())
                {
                    return std::unexpected(e_discovery_error::work_limit);
                }
                const auto target = map_executable(file, value->value, 4);
                if (target)
                {
                    target_word = elf::detail::u32(target->bytes, 0);
                }
            }
            auto& slot = slots.try_emplace(address,
                s_pointer_assignment_slot{address, *mapping, {}, {}, {}, 0, {}}).first->second;
            if (value)
            {
                slot.distinct_values.insert(value->value);
            }
            else
            {
                ++slot.unknown_values;
            }
            slot.stores.push_back({pc, word, std::move(*address_base), std::move(value),
                target_word.has_value(), target_word});
            ++result.stores;
        }
    }
    result.stores = 0;
    for (auto& [address, slot] : slots)
    {
        std::sort(slot.jump_pcs.begin(), slot.jump_pcs.end());
        result.indirect_slots += !slot.jump_pcs.empty();
        if (!slot.jump_pcs.empty() || std::any_of(slot.stores.begin(), slot.stores.end(),
            [](const s_pointer_assignment& store) { return store.executable_candidate; }))
        {
            result.stores += slot.stores.size();
            result.slots.push_back(std::move(slot));
        }
    }
    return result;
}
}
