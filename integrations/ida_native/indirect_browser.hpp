#pragma once

#include "flow_browser.hpp"
#include <ee_reference/indirect_target_audit.hpp>

namespace ee_ida
{
inline constexpr std::size_t max_indirect_rows = 65536;

enum class e_indirect_kind { linked_load, absolute_switch, relative_switch };

inline const char* indirect_kind_name(e_indirect_kind kind)
{
    using enum e_indirect_kind;
    switch (kind)
    {
    case linked_load: return "linked load";
    case absolute_switch: return "absolute switch";
    case relative_switch: return "relative switch";
    }
    return "unknown";
}

struct s_indirect_row
{
    e_indirect_kind kind;
    std::uint32_t start, jump_pc;
    std::optional<std::uint32_t> fallback, relative_base;
    analysis::s_table_target slot;
    s_candidate source_word, slot_word, target_word;
    std::optional<std::size_t> target_index;
    std::uint32_t table_program_flags;
};

struct s_indirect_report
{
    std::vector<s_indirect_row> rows;
    analysis::s_indirect_target_audit targets;
    std::size_t linked_loads = 0, absolute_switches = 0, relative_switches = 0;
    std::size_t words_examined = 0, switch_words_examined = 0;
};

inline std::expected<s_indirect_report, analysis::e_discovery_error> project_indirect(
    const ee::elf::c_file& file, const analysis::s_indirect_evidence& evidence,
    const analysis::s_pointer_entries& pointers, const s_scan& scan,
    std::size_t row_limit = max_indirect_rows, std::size_t correlation_work = 16000000)
{
    using namespace analysis;
    s_entry_audit entries{};
    entries.records.reserve(scan.rows.size());
    for (const auto& row : scan.rows)
    {
        entries.records.push_back(row.evidence);
    }
    auto targets = audit_indirect_targets(evidence, pointers, entries, correlation_work, row_limit);
    if (!targets)
    {
        return std::unexpected(targets.error());
    }
    s_indirect_report result{};
    result.targets = std::move(*targets);
    result.words_examined = evidence.words_examined;
    result.switch_words_examined = evidence.switches.words_examined;
    const auto append = [&](e_indirect_kind kind, std::uint32_t start, std::uint32_t jump,
        std::optional<std::uint32_t> fallback, const s_jump_table& table)
    {
        if (table.entries.size() > row_limit - result.rows.size())
        {
            return false;
        }
        s_candidate source{};
        source.evidence.address = jump;
        const auto mapping = map_executable(file, jump, 4);
        if (mapping)
        {
            source.evidence.file_offset = mapping->file_offset;
            source.evidence.first_word = ee::elf::detail::u32(mapping->bytes, 0);
        }
        for (const auto& slot : table.entries)
        {
            s_indirect_row row{kind, start, jump, fallback, table.relative_base, slot,
                source, {}, {}, {}, table.table_program_flags};
            row.slot_word.evidence.address = slot.slot_address;
            row.slot_word.evidence.file_offset = slot.slot_file_offset;
            row.slot_word.evidence.first_word = slot.raw;
            if (slot.status == e_table_target_status::executable_mapping &&
                slot.target && slot.target_word && slot.target_file_offset)
            {
                row.target_word.evidence.address = *slot.target;
                row.target_word.evidence.first_word = slot.target_word;
                row.target_word.evidence.file_offset = slot.target_file_offset;
                const auto found = std::lower_bound(result.targets.records.begin(),
                    result.targets.records.end(), *slot.target,
                    [](const s_indirect_target_record& record, std::uint32_t address)
                    {
                        return record.address < address;
                    });
                if (found != result.targets.records.end() && found->address == *slot.target)
                {
                    row.target_index = static_cast<std::size_t>(found - result.targets.records.begin());
                }
            }
            result.rows.push_back(std::move(row));
        }
        return true;
    };
    for (const auto& load : evidence.loads)
    {
        if (!append(e_indirect_kind::linked_load, load.start, load.jump_pc, {}, load.slot))
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        ++result.linked_loads;
    }
    for (const auto& site : evidence.switches.sites)
    {
        const bool relative = site.table.relative_base.has_value();
        if (!append(relative ? e_indirect_kind::relative_switch : e_indirect_kind::absolute_switch,
            site.start, site.jump_pc, site.fallback, site.table))
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        result.relative_switches += relative ? 1u : 0u;
        result.absolute_switches += relative ? 0u : 1u;
    }
    return result;
}

inline std::expected<s_indirect_report, analysis::e_discovery_error> inspect_indirect(
    const ee::elf::c_file& file, const s_scan& scan,
    analysis::s_switch_scan_limits limits = {})
{
    using namespace analysis;
    limits.entries = std::min(limits.entries, max_indirect_rows);
    const auto evidence = scan_indirect_evidence(file, {}, limits);
    if (!evidence)
    {
        return std::unexpected(evidence.error());
    }
    s_discovery_limits pointer_limits{};
    pointer_limits.entries = max_candidates;
    const auto pointers = discover_pointer_entries(file, pointer_limits,
        e_pointer_scan_policy::include_mixed_wax);
    if (!pointers)
    {
        return std::unexpected(pointers.error());
    }
    return project_indirect(file, *evidence, *pointers, scan, limits.entries);
}
}
