#pragma once

#include <ee_reference/jump_tables.hpp>
#include <ee_reference/version.hpp>

#include <ostream>

namespace ee_reference::analysis
{
inline void write_jump_table_json(std::ostream& out, const s_jump_table& table)
{
    out << std::dec << std::noshowpos
        << "{\"kind\":\"ee_jump_table_candidates\",\"interchange_version\":" << interchange_version
        << ",\"association\":\"embedded_elf\",\"evidence\":\"caller_selected_table\""
        << ",\"encoding\":\"" << (table.encoding == e_table_encoding::absolute32 ? "absolute32" : "signed_relative32")
        << "\",\"table_address\":" << table.address << ",\"table_program\":" << table.table_program
        << ",\"table_file_offset\":" << table.table_file_offset << ",\"relative_base\":";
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
        out << '}';
    }
    out << "]}\n";
}
}
