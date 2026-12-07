#pragma once

#include <ee_reference/object_dispatch.hpp>
#include <ee_reference/pointer_entries.hpp>

#include <map>
#include <tuple>

namespace ee_reference::analysis
{
struct s_table_installation
{
    std::uint32_t start, store_pc, table_address;
    unsigned receiver_register;
    std::int32_t receiver_offset;
    std::vector<std::uint32_t> words;
};

// LUI, optional same-register ADDIU/ORI, SW into a different nonzero
// base register. This is lexical store evidence, not a constructor,
// allocation, object identity, reaching definition or executed store.
inline std::optional<s_table_installation> inspect_table_installation(
    std::span<const std::uint8_t> code, std::uint32_t base, std::size_t index)
{
    const auto count = code.size() / 4u;
    if (base % 4u != 0 || code.size() % 4u != 0 ||
        code.size() > 0x100000000ULL - base || index >= count || count - index < 2u)
    {
        return {};
    }
    const auto word_at = [&](std::size_t i) { return elf::detail::u32(code, i * 4u); };
    const auto first = word_at(index);
    const auto reg = (first >> 16) & 31u;
    if ((first >> 21) != (15u << 5) || reg == 0)
    {
        return {};
    }
    const auto second = word_at(index + 1u);
    auto address = (first & 0xffffu) << 16;
    const auto op = second >> 26;
    const bool extended = (op == 9u || op == 13u) &&
        ((second >> 21) & 31u) == reg && ((second >> 16) & 31u) == reg;
    if (extended && count - index < 3u)
    {
        return {};
    }
    if (extended)
    {
        if (op == 9u)
        {
            address += static_cast<std::uint32_t>(static_cast<std::int16_t>(second & 0xffffu));
        }
        else
        {
            address |= second & 0xffffu;
        }
    }
    const auto store_index = index + (extended ? 2u : 1u);
    const auto store = word_at(store_index);
    const auto receiver = (store >> 21) & 31u;
    const auto offset = static_cast<std::int16_t>(store & 0xffffu);
    if ((store >> 26) != 43u || ((store >> 16) & 31u) != reg ||
        receiver == 0 || receiver == reg || address == 0 || address % 4u != 0 || offset % 4 != 0)
    {
        return {};
    }
    s_table_installation result{base + static_cast<std::uint32_t>(index * 4u),
        base + static_cast<std::uint32_t>(store_index * 4u), address, receiver, offset, {first}};
    if (extended)
    {
        result.words.push_back(second);
    }
    result.words.push_back(store);
    return result;
}

// Recover the low word written by a selected SW through a bounded lexical
// slice. Preserve intervening words; a register clobber, control transfer
// or unmodeled instruction terminates the observation.
inline std::optional<s_table_installation> inspect_table_installation_at_store(
    std::span<const std::uint8_t> code, std::uint32_t base, std::size_t index)
{
    if (base % 4u != 0 || code.size() % 4u != 0 ||
        code.size() > 0x100000000ULL - base || index >= code.size() / 4u)
    {
        return {};
    }
    const auto word_at = [&](std::size_t i) { return elf::detail::u32(code, i * 4u); };
    const auto store = word_at(index);
    const auto reg = (store >> 16) & 31u;
    const auto receiver = (store >> 21) & 31u;
    const auto offset = static_cast<std::int16_t>(store & 0xffffu);
    if ((store >> 26) != 43u || reg == 0 || receiver == 0 ||
        reg == receiver || offset % 4 != 0)
    {
        return {};
    }
    std::optional<std::uint32_t> extension;
    for (std::size_t i = index, count = 0; i != 0 && count < 12u; ++count)
    {
        --i;
        const auto word = word_at(i);
        const auto op = word >> 26;
        const auto rs = (word >> 21) & 31u;
        const auto rt = (word >> 16) & 31u;
        const auto rd = (word >> 11) & 31u;
        const auto pc = base + static_cast<std::uint32_t>(i * 4u);
        if (ee_transfer(pc, word).kind != e_ee_transfer::linear)
        {
            break;
        }
        if (word == 0)
        {
            continue;
        }
        if (op == 15u && rs == 0 && rt == reg)
        {
            auto address = (word & 0xffffu) << 16;
            if (extension)
            {
                if ((*extension >> 26) == 9u)
                {
                    address += static_cast<std::uint32_t>(static_cast<std::int16_t>(*extension & 0xffffu));
                }
                else
                {
                    address |= *extension & 0xffffu;
                }
            }
            if (address == 0 || address % 4u != 0)
            {
                break;
            }
            s_table_installation result{pc, base + static_cast<std::uint32_t>(index * 4u),
                address, receiver, offset, {}};
            for (auto j = i; j <= index; ++j)
            {
                result.words.push_back(word_at(j));
            }
            return result;
        }
        if ((op == 9u || op == 13u) && rs == reg && rt == reg && !extension)
        {
            extension = word;
            continue;
        }
        if ((op >= 8u && op <= 15u) || op == 25u || op == 35u || op == 55u)
        {
            if (rt == reg)
            {
                break;
            }
            continue;
        }
        if (op == 43u || op == 63u)
        {
            continue;
        }
        if (op == 0 && (word & 0x7c0u) == 0 &&
            ((word & 63u) == 33u || (word & 63u) == 37u || (word & 63u) == 45u) && rd != reg)
        {
            continue;
        }
        break;
    }
    return {};
}

struct s_vtable_store
{
    s_table_installation installation;
    std::size_t source_section, table_section, table_program;
    std::uint64_t source_file_offset, table_file_offset;
    std::uint32_t run_address, table_section_flags, table_program_flags;
    std::size_t run_words;
    std::vector<std::uint32_t> prefix_words;
};

struct s_dispatch_shape
{
    std::int32_t receiver_offset, table_offset;
    std::vector<std::uint32_t> jump_pcs;
};

struct s_vtable_slot_candidate
{
    std::size_t store_index, shape_index;
    std::uint32_t slot_address, linked_target;
    std::uint64_t slot_file_offset;
};

struct s_vtable_evidence
{
    std::vector<s_vtable_store> stores;
    std::vector<s_dispatch_shape> shapes;
    std::vector<s_vtable_slot_candidate> slots;
    std::size_t words_examined = 0, sections_rejected = 0, ambiguous_bases = 0;
    std::size_t pointer_runs = 0, pointer_families = 0;
};

// Reuse the mixed pointer scan, but only exact bases inside observed
// contiguous runs or two observed zero words immediately before a run qualify.
// Fixed-stride families are counted separately,
// never interpreted as vtables. Group dispatches by both signed offsets;
// a matching shape is NOT a receiver alias or a resolved control-flow edge.
inline std::expected<s_vtable_evidence, e_discovery_error> scan_vtable_evidence(
    const elf::c_file& file, s_discovery_limits limits = {})
{
    const auto pointers = discover_pointer_entries(file, limits, e_pointer_scan_policy::include_mixed_wax);
    if (!pointers)
    {
        return std::unexpected(pointers.error());
    }
    const auto dispatch = scan_object_dispatch(file,
        {limits.words, limits.entries, limits.entries, limits.mapping_work});
    if (!dispatch)
    {
        return std::unexpected(dispatch.error());
    }
    s_vtable_evidence result;
    result.pointer_runs = pointers->pointer_runs;
    result.pointer_families = pointers->families.size();
    std::map<std::pair<std::int32_t, std::int32_t>, std::vector<std::uint32_t>> shapes;
    for (const auto& site : dispatch->sites)
    {
        std::int32_t first_offset = 0, second_offset = 0;
        unsigned loads = 0;
        for (const auto& step : site.dependencies)
        {
            if (step.load)
            {
                if (loads++ == 0)
                {
                    first_offset = step.offset;
                }
                else
                {
                    second_offset = step.offset;
                }
            }
        }
        shapes[{first_offset, second_offset}].push_back(site.jump_pc);
    }
    for (auto& [offsets, pcs] : shapes)
    {
        result.shapes.push_back({offsets.first, offsets.second, std::move(pcs)});
    }
    std::map<std::uint32_t, const s_pointer_entry*> by_address;
    std::map<std::pair<std::size_t, std::uint32_t>, const s_pointer_entry*> by_section;
    for (const auto& pointer : pointers->entries)
    {
        if (!pointer.run_address)
        {
            continue;
        }
        const auto [position, inserted] = by_address.emplace(pointer.source_address, &pointer);
        if (!inserted)
        {
            position->second = nullptr;
        }
        by_section.emplace(std::pair{pointer.source_section, pointer.source_address}, &pointer);
    }
    auto budget = limits.mapping_work;
    auto correlation_work = limits.mapping_work;
    std::set<std::uint32_t> seen;
    for (unsigned i = 0; i < file.header().shnum; ++i)
    {
        const auto section = *file.section(i);
        if (section.type != 1u || (section.flags & 6u) != 6u || section.size == 0)
        {
            continue;
        }
        if (file.header().phnum > budget)
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        budget -= file.header().phnum;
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
            if ((elf::detail::u32(code->bytes, w * 4u) >> 26) != 43u)
            {
                continue;
            }
            auto installation = inspect_table_installation_at_store(code->bytes, section.addr, w);
            if (!installation || !seen.insert(installation->store_pc).second)
            {
                continue;
            }
            auto base = by_address.find(installation->table_address);
            std::vector<std::uint32_t> prefix_words;
            if (base == by_address.end() && installation->table_address <= 0xfffffff7u)
            {
                base = by_address.find(installation->table_address + 8u);
                if (base != by_address.end() && base->second)
                {
                    const auto& first = *base->second;
                    const auto storage = *file.section(first.source_section);
                    if (first.run_address != first.source_address ||
                        installation->table_address < storage.addr || first.source_file_offset < 8u)
                    {
                        continue;
                    }
                    if (file.header().phnum > budget)
                    {
                        return std::unexpected(e_discovery_error::work_limit);
                    }
                    budget -= file.header().phnum;
                    const auto prefix = map_file_backed_words(file, installation->table_address, 8);
                    if (!prefix || prefix->program_index != first.source_program ||
                        prefix->file_offset + 8u != first.source_file_offset ||
                        elf::detail::u32(prefix->bytes, 0) != 0 ||
                        elf::detail::u32(prefix->bytes, 4) != 0)
                    {
                        continue;
                    }
                    prefix_words = {0, 0};
                }
            }
            if (base == by_address.end())
            {
                continue;
            }
            if (!base->second)
            {
                ++result.ambiguous_bases;
                continue;
            }
            const auto& pointer = *base->second;
            if (result.stores.size() >= limits.entries)
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
            const auto store_index = result.stores.size();
            const auto source_offset = code->file_offset + (installation->start - section.addr);
            const auto table_offset = pointer.source_file_offset - prefix_words.size() * 4u;
            result.stores.push_back({std::move(*installation), i, pointer.source_section,
                pointer.source_program, source_offset, table_offset,
                *pointer.run_address, pointer.source_flags, file.program(pointer.source_program)->flags,
                pointer.run_words, std::move(prefix_words)});
            const auto& store = result.stores.back().installation;
            const auto first = std::lower_bound(result.shapes.begin(), result.shapes.end(), store.receiver_offset,
                [](const s_dispatch_shape& shape, std::int32_t offset) { return shape.receiver_offset < offset; });
            for (auto shape = first; shape != result.shapes.end() &&
                shape->receiver_offset == store.receiver_offset; ++shape)
            {
                if (correlation_work == 0)
                {
                    return std::unexpected(e_discovery_error::work_limit);
                }
                --correlation_work;
                const auto address = std::int64_t{store.table_address} + shape->table_offset;
                if (address < 0 || address > 0xffffffffLL)
                {
                    continue;
                }
                const auto slot = by_section.find({pointer.source_section, static_cast<std::uint32_t>(address)});
                if (slot == by_section.end() || slot->second->run_address != pointer.run_address)
                {
                    continue;
                }
                if (result.slots.size() >= limits.entries)
                {
                    return std::unexpected(e_discovery_error::work_limit);
                }
                result.slots.push_back({store_index, static_cast<std::size_t>(shape - result.shapes.begin()),
                    slot->second->source_address, slot->second->target, slot->second->source_file_offset});
            }
        }
    }
    return result;
}
}
