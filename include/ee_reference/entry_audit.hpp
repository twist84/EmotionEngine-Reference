#pragma once

#include <ee_reference/entry_patterns.hpp>
#include <ee_reference/pointer_entries.hpp>
#include <ee_reference/table_data.hpp>

#include <map>

namespace ee_reference::analysis
{
enum class e_entry_disposition { retain_candidate, withhold_data_hint, conflicting_evidence };

constexpr std::string_view entry_disposition_name(e_entry_disposition value)
{
    switch (value)
    {
    case e_entry_disposition::retain_candidate: return "retain_candidate";
    case e_entry_disposition::withhold_data_hint: return "withhold_data_hint";
    case e_entry_disposition::conflicting_evidence: return "conflicting_evidence";
    }
    return "unknown";
}

enum class e_pointer_flow_evidence
{
    not_examined, return_candidate, unresolved_transfer, incomplete_flow, node_limit, no_return
};

constexpr std::string_view pointer_flow_evidence_name(e_pointer_flow_evidence value)
{
    switch (value)
    {
    case e_pointer_flow_evidence::not_examined: return "not_examined";
    case e_pointer_flow_evidence::return_candidate: return "return_candidate";
    case e_pointer_flow_evidence::unresolved_transfer: return "unresolved_transfer";
    case e_pointer_flow_evidence::incomplete_flow: return "incomplete_flow";
    case e_pointer_flow_evidence::node_limit: return "node_limit";
    case e_pointer_flow_evidence::no_return: return "no_return";
    }
    return "unknown";
}

struct s_pointer_flow_boundaries
{
    std::size_t returns = 0, unresolved = 0, unknown_selector = 0,
        recognized_stop = 0, missing = 0, missing_delay = 0,
        complex_delay = 0, undefined_link = 0;
    std::size_t selector_unknown = 0, selector_outside_support = 0, selector_literal = 0;
    std::size_t stop_transfer_fields = 0, stop_exception_effect = 0,
        stop_system_context = 0, stop_other = 0;
    std::optional<std::uint32_t> first_incomplete_pc, first_incomplete_word;
};

inline s_pointer_flow_boundaries observe_pointer_flow_boundaries(const s_ee_flow& flow)
{
    s_pointer_flow_boundaries result;
    for (const auto& node : flow.nodes)
    {
        bool incomplete = false;
        switch (node.boundary)
        {
        case e_ee_boundary::indirect:
            if (node.word == 0x03e00008u)
            {
                ++result.returns;
            }
            else if (!node.transfer.link)
            {
                ++result.unresolved;
            }
            else if (node.successors.empty())
            {
                ++result.undefined_link;
                incomplete = true;
            }
            break;
        case e_ee_boundary::stop:
        {
            const auto word = node.word.value_or(0);
            const auto decoded = decode_ee(word);
            if (node.word && decoded.status == e_selector_status::recognized)
            {
                ++result.recognized_stop;
                const auto name = decoded.instruction ? decoded.instruction->name : std::string_view{};
                const auto effects = decoded.instruction ? decoded.instruction->effect_hints : std::string_view{};
                const auto op = word >> 26;
                if (((name == "jr" || name == "jalr") && ((word & 0x001f07c0u) != 0 ||
                    (name == "jr" && (word & 0x0000f800u) != 0))) ||
                    ((op == 6u || op == 7u || op == 22u || op == 23u) && (word & 0x001f0000u) != 0))
                {
                    ++result.stop_transfer_fields;
                }
                else if (name == "eret" || name == "tlbwi" || name == "tlbwr" || name == "mtc0")
                {
                    ++result.stop_system_context;
                }
                else if (name == "syscall" || name == "break" ||
                    effects.find("exception") != std::string_view::npos ||
                    effects.find("trap") != std::string_view::npos)
                {
                    ++result.stop_exception_effect;
                }
                else
                {
                    ++result.stop_other;
                }
            }
            else
            {
                ++result.unknown_selector;
                if (node.word && decoded.status == e_selector_status::outside_observed_support)
                {
                    ++result.selector_outside_support;
                }
                else if (node.word && decoded.status == e_selector_status::literal)
                {
                    ++result.selector_literal;
                }
                else
                {
                    ++result.selector_unknown;
                }
            }
            incomplete = true;
            break;
        }
        case e_ee_boundary::missing:
            ++result.missing;
            incomplete = true;
            break;
        case e_ee_boundary::missing_delay:
            ++result.missing_delay;
            incomplete = true;
            break;
        case e_ee_boundary::complex_delay:
            ++result.complex_delay;
            incomplete = true;
            break;
        default:
            break;
        }
        if (incomplete && (!result.first_incomplete_pc || node.pc < *result.first_incomplete_pc))
        {
            result.first_incomplete_pc = node.pc;
            result.first_incomplete_word = node.word;
        }
    }
    return result;
}

struct s_entry_audit_record
{
    std::uint32_t address = 0;
    std::size_t elf_entries = 0, symbols = 0, calls = 0, frames = 0, leaves = 0, tail_stubs = 0;
    std::size_t pointers = 0, array_slots = 0, family_memberships = 0;
    std::size_t mixed_pointers = 0;
    bool pointer_only = false;
    e_pointer_flow_evidence pointer_flow = e_pointer_flow_evidence::not_examined;
    std::size_t pointer_flow_nodes = 0;
    s_pointer_flow_boundaries pointer_boundaries;
    std::size_t executable_sections = 0, data_sections = 0, section_conflicts = 0;
    std::optional<std::size_t> program;
    std::optional<std::uint64_t> file_offset;
    std::optional<std::uint32_t> first_word;
    std::optional<e_selector_status> selector;
    std::optional<std::size_t> path_bytes, text_bytes, identifier_bytes, small_scalar_words;
    e_entry_disposition disposition = e_entry_disposition::retain_candidate;
};

struct s_entry_audit
{
    std::vector<s_entry_audit_record> records;
    std::size_t retained = 0, withheld = 0, conflicts = 0;
    std::size_t pointer_returns = 0, pointer_unresolved = 0, pointer_incomplete = 0,
        pointer_node_limited = 0, pointer_no_return = 0;
};

// Narrow NUL-terminated printable ASCII prose hint. Do not infer that
// arbitrary printable bytes, identifiers or unterminated data are text.
inline std::optional<std::size_t> observe_text_prefix(std::span<const std::uint8_t> bytes)
{
    std::size_t letters = 0, spaces = 0;
    for (std::size_t i = 0; i < bytes.size() && i < 128u; ++i)
    {
        const auto ch = bytes[i];
        if (ch == 0)
        {
            if (i >= 12u && letters >= 8u && spaces != 0)
            {
                return i;
            }
            break;
        }
        if (ch < 32u || ch > 126u)
        {
            break;
        }
        letters += ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z')) ? 1u : 0u;
        spaces += ch == ' ' ? 1u : 0u;
    }
    return {};
}

// Restricted ASCII identifier-like prefix: at least eight characters,
// four letters, a leading letter and a NUL within 128 bytes. Lexical
// evidence only; do not infer that the target is a string or data.
inline std::optional<std::size_t> observe_identifier_prefix(std::span<const std::uint8_t> bytes)
{
    const auto letter = [](std::uint8_t ch)
    {
        return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
    };
    if (bytes.empty() || !letter(bytes.front()))
    {
        return {};
    }
    std::size_t letters = 0;
    for (std::size_t i = 0; i < bytes.size() && i < 128u; ++i)
    {
        const auto ch = bytes[i];
        if (ch == 0)
        {
            return i >= 8u && letters >= 4u ? std::optional<std::size_t>{i} : std::nullopt;
        }
        if (!path_alphanumeric(ch) && ch != '_')
        {
            break;
        }
        letters += letter(ch) ? 1u : 0u;
    }
    return {};
}

// Eight consecutive zero-extended 16-bit values with a nontrivial
// distribution. Small instruction words can also match; no data verdict.
inline bool observe_small_scalar_prefix(std::span<const std::uint8_t> bytes)
{
    constexpr std::size_t count = 8;
    if (bytes.size() < count * 4u)
    {
        return false;
    }
    std::array<std::uint32_t, count> values{};
    std::size_t nonzero = 0, distinct = 0;
    for (std::size_t i = 0; i < count; ++i)
    {
        const auto value = elf::detail::u32(bytes, i * 4u);
        if (value > 0xffffu)
        {
            return false;
        }
        nonzero += value != 0 ? 1u : 0u;
        bool seen = false;
        for (std::size_t j = 0; j < i; ++j)
        {
            seen = seen || values[j] == value;
        }
        distinct += !seen ? 1u : 0u;
        values[i] = value;
    }
    return nonzero >= 4u && distinct >= 3u;
}

// Independent source scans each receive the caller's limits. The union
// has its own entry and mapping/section-work budget. No source evidence
// is deleted and no inferred owner or reachability is introduced.
inline std::expected<s_entry_audit, e_discovery_error> audit_entry_candidates(
    const elf::c_file& file, s_discovery_limits limits = {},
    e_pointer_scan_policy policy = e_pointer_scan_policy::data_sections)
{
    const auto entries = discover_entries(file, true, limits);
    if (!entries)
    {
        return std::unexpected(entries.error());
    }
    const auto patterns = discover_entry_patterns(file, limits);
    if (!patterns)
    {
        return std::unexpected(patterns.error());
    }
    const auto pointers = discover_pointer_entries(file, limits, policy);
    if (!pointers)
    {
        return std::unexpected(pointers.error());
    }
    std::map<std::uint32_t, s_entry_audit_record> records;
    const auto record = [&](std::uint32_t address) -> s_entry_audit_record*
    {
        const auto existing = records.find(address);
        if (existing != records.end())
        {
            return &existing->second;
        }
        if (records.size() >= limits.entries)
        {
            return nullptr;
        }
        auto& item = records[address];
        item.address = address;
        return &item;
    };
    const auto add = [&](const s_entry_candidates& candidates)
    {
        for (const auto& entry : candidates.entries)
        {
            auto* item = record(entry.address);
            if (!item)
            {
                return false;
            }
            switch (entry.evidence)
            {
            case e_entry_evidence::elf_entry: ++item->elf_entries; break;
            case e_entry_evidence::elf_function_symbol: ++item->symbols; break;
            case e_entry_evidence::direct_jal: ++item->calls; break;
            case e_entry_evidence::stack_frame: ++item->frames; break;
            case e_entry_evidence::leaf_return: ++item->leaves; break;
            case e_entry_evidence::tail_stub: ++item->tail_stubs; break;
            }
        }
        return true;
    };
    if (!add(*entries) || !add(*patterns))
    {
        return std::unexpected(e_discovery_error::work_limit);
    }
    std::map<std::pair<std::size_t, std::uint32_t>, std::uint32_t> slots;
    for (const auto& pointer : pointers->entries)
    {
        auto* item = record(pointer.target);
        if (!item)
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        ++item->pointers;
        if ((pointer.source_flags & 7u) == 7u)
        {
            ++item->mixed_pointers;
        }
        if (pointer.run_address)
        {
            ++item->array_slots;
        }
        slots.emplace(std::pair{pointer.source_section, pointer.source_address}, pointer.target);
    }
    for (const auto& family : pointers->families)
    {
        for (std::size_t row = 0; row < family.rows; ++row)
        {
            const auto slot = family.first_slot + static_cast<std::uint32_t>(row) * family.stride_bytes;
            const auto found = slots.find({family.source_section, slot});
            if (found != slots.end())
            {
                ++records.at(found->second).family_memberships;
            }
        }
    }
    s_entry_audit result;
    auto budget = limits.mapping_work;
    auto flow_budget = limits.mapping_work;
    const auto flow_cost = std::size_t{file.header().phnum};
    const auto cost = std::size_t{file.header().phnum} * 2u + file.header().shnum;
    for (auto& [address, item] : records)
    {
        if (budget < cost)
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        budget -= cost;
        const auto mapping = map_executable(file, address, 4);
        if (mapping)
        {
            item.program = mapping->program_index;
            item.file_offset = mapping->file_offset;
            item.first_word = elf::detail::u32(mapping->bytes, 0);
            item.selector = decode_ee(*item.first_word).status;
            const auto program = *file.program(mapping->program_index);
            const auto bytes = file.program_bytes(mapping->program_index)->subspan(
                static_cast<std::size_t>(address - program.vaddr));
            const auto path = observe_path_prefix(bytes);
            const auto text = observe_text_prefix(bytes);
            const auto identifier = !path && !text ? observe_identifier_prefix(bytes) : std::nullopt;
            const auto length = path ? path : text ? text : identifier;
            if (length)
            {
                const auto rounded = static_cast<std::uint32_t>((*length + 4u) & ~std::size_t{3});
                const auto whole = map_executable(file, address, rounded);
                if (whole && whole->program_index == mapping->program_index &&
                    whole->file_offset == mapping->file_offset)
                {
                    item.path_bytes = path;
                    item.text_bytes = text;
                    item.identifier_bytes = identifier;
                }
            }
            if (observe_small_scalar_prefix(bytes))
            {
                if (budget < flow_cost)
                {
                    return std::unexpected(e_discovery_error::work_limit);
                }
                budget -= flow_cost;
                const auto whole = map_executable(file, address, 32);
                if (whole && whole->program_index == mapping->program_index &&
                    whole->file_offset == mapping->file_offset)
                {
                    item.small_scalar_words = 8;
                }
            }
            const auto end = std::uint64_t{address} + 4u;
            for (unsigned i = 0; i < file.header().shnum; ++i)
            {
                const auto section = *file.section(i);
                const auto stop = std::uint64_t{section.addr} + section.size;
                if ((section.flags & 2u) == 0 || section.size == 0 ||
                    section.addr >= end || address >= stop)
                {
                    continue;
                }
                if (section.type != 1u || section.addr > address || stop < end ||
                    stop > 0x100000000ULL ||
                    std::uint64_t{section.offset} + (address - section.addr) != mapping->file_offset)
                {
                    ++item.section_conflicts;
                }
                else if ((section.flags & 4u) != 0)
                {
                    ++item.executable_sections;
                }
                else
                {
                    ++item.data_sections;
                }
            }
        }
        const bool positive = item.elf_entries != 0 || item.symbols != 0 ||
            item.frames != 0 || item.leaves != 0 || item.tail_stubs != 0;
        item.pointer_only = item.pointers != 0 && !positive && item.calls == 0;
        const bool negative = item.path_bytes || item.text_bytes ||
            (item.data_sections != 0 && item.executable_sections == 0);
        const bool conflict = !mapping || item.section_conflicts != 0 ||
            (item.data_sections != 0 && item.executable_sections != 0) ||
            (negative && positive);
        if (conflict)
        {
            item.disposition = e_entry_disposition::conflicting_evidence;
            ++result.conflicts;
        }
        else if (negative)
        {
            item.disposition = e_entry_disposition::withhold_data_hint;
            ++result.withheld;
        }
        else
        {
            ++result.retained;
        }
        // The mixed-section audit adds a deliberately small independent
        // flow observation for retained pointer-only candidates. Other
        // evidence/dispositions remain unchanged. No flow success implies
        // a function boundary, and no failed walk is a data verdict.
        if (policy == e_pointer_scan_policy::include_mixed_wax && item.pointer_only &&
            item.disposition == e_entry_disposition::retain_candidate)
        {
            bool exhausted = false;
            const auto flow = inspect_ee_flow(address, [&](std::uint32_t pc) -> std::optional<std::uint32_t>
            {
                if (flow_budget < flow_cost)
                {
                    exhausted = true;
                    return std::nullopt;
                }
                flow_budget -= flow_cost;
                const auto mapped = map_executable(file, pc, 4);
                return mapped ? std::optional<std::uint32_t>{elf::detail::u32(mapped->bytes, 0)} : std::nullopt;
            }, {}, 64, e_ee_flow_policy::intraprocedural_candidates);
            if (exhausted)
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
            if (!flow)
            {
                if (flow.error() == e_ee_flow_error::node_limit)
                {
                    item.pointer_flow = e_pointer_flow_evidence::node_limit;
                    ++result.pointer_node_limited;
                }
                else
                {
                    item.pointer_flow = e_pointer_flow_evidence::incomplete_flow;
                    ++result.pointer_incomplete;
                }
            }
            else
            {
                item.pointer_flow_nodes = flow->nodes.size();
                item.pointer_boundaries = observe_pointer_flow_boundaries(*flow);
                const auto& boundaries = item.pointer_boundaries;
                const bool incomplete = boundaries.first_incomplete_pc.has_value();
                const bool indirect = boundaries.unresolved != 0;
                const bool returned = boundaries.returns != 0;
                if (incomplete)
                {
                    item.pointer_flow = e_pointer_flow_evidence::incomplete_flow;
                    ++result.pointer_incomplete;
                }
                else if (indirect)
                {
                    item.pointer_flow = e_pointer_flow_evidence::unresolved_transfer;
                    ++result.pointer_unresolved;
                }
                else if (returned)
                {
                    item.pointer_flow = e_pointer_flow_evidence::return_candidate;
                    ++result.pointer_returns;
                }
                else
                {
                    item.pointer_flow = e_pointer_flow_evidence::no_return;
                    ++result.pointer_no_return;
                }
            }
        }
        result.records.push_back(item);
    }
    return result;
}
}
