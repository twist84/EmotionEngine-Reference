#pragma once

#include <ee_reference/entry_audit.hpp>
#include <ee_reference/loaded_transfers.hpp>

namespace ee_reference::analysis
{
struct s_indirect_target_record
{
    std::uint32_t address = 0;
    std::size_t loaded_slots = 0, switch_slots = 0, relative_slots = 0;
    std::size_t raw_pointer_slots = 0, array_slots = 0, family_slots = 0;
    std::optional<e_entry_disposition> entry_disposition;
    std::uint32_t first_word = 0;
    e_selector_status selector = e_selector_status::unknown;
};

struct s_indirect_target_audit
{
    std::vector<s_indirect_target_record> records;
    std::size_t invalid_slots = 0, mapped_slots = 0, existing_entries = 0,
        additional_targets = 0, retained_entries = 0;
};

// Correlate exact absolute slot/target pairs, not just target addresses.
// Relative slots cannot be corroborated by raw absolute-pointer evidence.
// Only mapped destinations enter the union; invalid slots remain counted
// and the underlying indirect scan still retains all raw observations.
inline std::expected<s_indirect_target_audit, e_discovery_error> audit_indirect_targets(
    const s_indirect_evidence& indirect, const s_pointer_entries& pointers,
    const s_entry_audit& entries, std::size_t max_work = 16000000,
    std::size_t max_records = 1000000)
{
    using t_slot = std::pair<std::size_t, std::uint32_t>;
    using t_pair = std::pair<std::uint32_t, std::uint32_t>;
    struct s_source
    {
        bool array = false, family = false;
    };
    auto budget = max_work;
    const auto charge = [&]()
    {
        if (budget == 0)
        {
            return false;
        }
        --budget;
        return true;
    };
    std::set<t_slot> family_slots;
    for (const auto& family : pointers.families)
    {
        for (std::size_t i = 0; i < family.rows; ++i)
        {
            if (!charge())
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
            const auto offset = std::uint64_t{i} * family.stride_bytes;
            if (offset > 0xffffffffULL - family.first_slot)
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
            family_slots.emplace(family.source_section,
                family.first_slot + static_cast<std::uint32_t>(offset));
        }
    }
    std::map<t_pair, s_source> sources;
    for (const auto& pointer : pointers.entries)
    {
        if (!charge())
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        auto& source = sources[{pointer.source_address, pointer.target}];
        source.array = source.array || pointer.run_address.has_value();
        source.family = source.family || family_slots.contains({pointer.source_section, pointer.source_address});
    }
    std::map<std::uint32_t, e_entry_disposition> known;
    for (const auto& entry : entries.records)
    {
        if (!charge())
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        known.emplace(entry.address, entry.disposition);
    }
    s_indirect_target_audit result;
    std::map<std::uint32_t, s_indirect_target_record> records;
    const auto add = [&](const s_table_target& slot, bool loaded, bool relative)
    {
        if (!charge())
        {
            return false;
        }
        if (slot.status != e_table_target_status::executable_mapping ||
            !slot.target || !slot.target_word || !slot.target_selector)
        {
            ++result.invalid_slots;
            return true;
        }
        ++result.mapped_slots;
        if (!records.contains(*slot.target) && records.size() >= max_records)
        {
            return false;
        }
        auto& record = records[*slot.target];
        record.address = *slot.target;
        record.first_word = *slot.target_word;
        record.selector = *slot.target_selector;
        if (loaded)
        {
            ++record.loaded_slots;
        }
        else
        {
            ++record.switch_slots;
            record.relative_slots += relative ? 1u : 0u;
        }
        if (!relative)
        {
            const auto source = sources.find({slot.slot_address, *slot.target});
            if (source != sources.end())
            {
                ++record.raw_pointer_slots;
                record.array_slots += source->second.array ? 1u : 0u;
                record.family_slots += source->second.family ? 1u : 0u;
            }
        }
        return true;
    };
    for (const auto& load : indirect.loads)
    {
        for (const auto& slot : load.slot.entries)
        {
            if (!add(slot, true, false))
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
        }
    }
    for (const auto& site : indirect.switches.sites)
    {
        for (const auto& slot : site.table.entries)
        {
            if (!add(slot, false, site.table.relative_base.has_value()))
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
        }
    }
    for (auto& [address, record] : records)
    {
        const auto entry = known.find(address);
        if (entry != known.end())
        {
            record.entry_disposition = entry->second;
            ++result.existing_entries;
            result.retained_entries += entry->second == e_entry_disposition::retain_candidate ? 1u : 0u;
        }
        else
        {
            ++result.additional_targets;
        }
        result.records.push_back(record);
    }
    return result;
}
}
