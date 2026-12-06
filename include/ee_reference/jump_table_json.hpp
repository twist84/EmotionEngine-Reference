#pragma once

#include <ee_reference/indexed_switch.hpp>
#include <ee_reference/table_relocations.hpp>
#include <ee_reference/table_sections.hpp>
#include <ee_reference/table_data.hpp>
#include <ee_reference/version.hpp>

#include <ostream>

namespace ee_reference::analysis
{
inline void write_jump_table_json(std::ostream& out, const s_jump_table& table, const s_indexed_switch* site = nullptr, const s_table_relocations* relocations = nullptr,
    const s_table_sections* sections = nullptr, const s_table_data* data = nullptr)
{
    out << std::dec << std::noshowpos
        << "{\"kind\":\"ee_jump_table_candidates\",\"interchange_version\":" << interchange_version
        << ",\"association\":\"embedded_elf\",\"evidence\":\""
        << (site ? "indexed_guard_pattern" : "caller_selected_table") << '"'
        << ",\"encoding\":\"" << (table.encoding == e_table_encoding::absolute32 ? "absolute32" : "signed_relative32")
        << "\",\"table_address\":" << table.address << ",\"table_program\":" << table.table_program
        << ",\"table_file_offset\":" << table.table_file_offset
        << ",\"table_program_flags\":" << table.table_program_flags << ",\"relative_base\":";
    const auto number = [&out](const auto& value)
    {
        if (value)
        {
            out << *value;
        }
        else
        {
            out << "null";
        }
    };
    number(table.relative_base);
    if (site)
    {
        out << ",\"site_address\":" << site->start << ",\"site_file_offset\":" << site->file_offset
            << ",\"site_program\":" << site->program << ",\"fallback\":" << site->fallback
            << ",\"jump_pc\":" << site->jump_pc << ",\"caller_gp\":";
        number(site->gp);
        out << ",\"source_words\":[";
        for (std::size_t i = 0; i < site->words.size(); ++i)
        {
            if (i != 0)
            {
                out << ',';
            }
            out << site->words[i];
        }
        out << ']';
    }
    out << ",\"entries\":[";
    bool comma = false;
    for (const auto& entry : table.entries)
    {
        if (comma)
        {
            out << ',';
        }
        comma = true;
        out << "{\"slot_address\":" << entry.slot_address << ",\"slot_file_offset\":" << entry.slot_file_offset
            << ",\"raw\":" << entry.raw << ",\"displacement\":";
        number(entry.displacement);
        out << ",\"target\":";
        number(entry.target);
        out << ",\"status\":\"" << table_target_status_name(entry.status) << "\",\"target_program\":";
        number(entry.target_program);
        out << ",\"target_file_offset\":";
        number(entry.target_file_offset);
        out << ",\"target_word\":";
        number(entry.target_word);
        out << ",\"target_selector_status\":";
        if (entry.target_selector)
        {
            const char* status = "unknown";
            switch (*entry.target_selector)
            {
            case e_selector_status::recognized: status = "recognized"; break;
            case e_selector_status::outside_observed_support: status = "outside_observed_support"; break;
            case e_selector_status::literal: status = "literal"; break;
            case e_selector_status::unknown: break;
            }
            out << '"' << status << '"';
        }
        else
        {
            out << "null";
        }
        out << '}';
    }
    out << ']';
    if (relocations)
    {
        const char* status = relocations->status == e_table_relocation_status::complete ? "complete"
            : relocations->status == e_table_relocation_status::malformed ? "malformed" : "work_limit";
        out << ",\"relocation_status\":\"" << status << "\",\"relocations_examined\":"
            << relocations->examined << ",\"relocations\":[";
        const auto write_records = [&](const auto& records)
        {
            bool separator = false;
            for (const auto& rel : records)
            {
                if (separator)
                {
                    out << ',';
                }
                separator = true;
                out << "{\"slot_address\":" << rel.slot_address << ",\"relocation_section\":" << rel.relocation_section
                    << ",\"relocation_index\":" << rel.relocation_index << ",\"target_section\":" << rel.target_section
                    << ",\"symbol_table\":" << rel.symbol_table << ",\"info\":" << rel.info
                    << ",\"symbol_index\":" << rel.symbol_index << ",\"type\":" << (rel.info & 0xffu)
                    << ",\"explicit_addend\":";
                number(rel.explicit_addend);
                out << '}';
            }
            out << ']';
        };
        write_records(relocations->records);
        out << ",\"other_relocations\":[";
        write_records(relocations->other_records);
    }
    if (sections)
    {
        out << ",\"section_status\":\"" << (sections->complete ? "complete" : "work_limit")
            << "\",\"sections_examined\":" << sections->examined << ",\"section_observations\":[";
        bool separator = false;
        for (const auto& record : sections->records)
        {
            if (separator)
            {
                out << ',';
            }
            separator = true;
            out << "{\"slot_address\":";
            number(record.slot_address);
            out << ",\"section\":" << record.section << ",\"type\":" << record.type
                << ",\"flags\":" << record.flags << ",\"address\":" << record.address
                << ",\"size\":" << record.size << ",\"offset\":" << record.offset
                << ",\"relation\":\"" << section_relation_name(record.relation) << "\"}";
        }
        out << ']';
    }
    if (data)
    {
        out << ",\"data_status\":\"" << (data->complete ? "complete" : "work_limit")
            << "\",\"target_data_observations\":[";
        bool separator = false;
        for (const auto& record : data->records)
        {
            if (separator)
            {
                out << ',';
            }
            separator = true;
            out << "{\"slot_address\":" << record.slot_address << ",\"target\":" << record.target
                << ",\"mapping_error\":";
            if (record.mapping_error)
            {
                out << '"' << table_mapping_error_name(*record.mapping_error) << '"';
            }
            else
            {
                out << "null";
            }
            out << ",\"program\":";
            number(record.program);
            out << ",\"file_offset\":";
            number(record.file_offset);
            out << ",\"program_flags\":";
            number(record.program_flags);
            out << ",\"first_word\":";
            number(record.first_word);
            out << ",\"path_like_bytes\":";
            number(record.path_like_bytes);
            out << '}';
        }
        out << ']';
    }
    out << "}\n";
}
}
