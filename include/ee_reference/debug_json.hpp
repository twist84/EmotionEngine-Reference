#pragma once

#include <ee_reference/elf_json.hpp>
#include <ee_reference/mdebug.hpp>
#include <ee_reference/dvp.hpp>

namespace ee_reference::elf
{
namespace json_detail
{
inline void bytes_hex(std::ostream& out, std::span<const std::uint8_t> bytes)
{
    out.put('"');
    for (const auto byte : bytes)
    {
        byte_hex(out, byte);
    }
    out.put('"');
}
}

inline void write_mdebug_header_json(std::ostream& out, const s_mdebug_header& header,
    std::size_t section_index, const s_section& section)
{
    json_detail::begin(out, "mdebug_header");
    out << ",\"section_index\":" << section_index << ",\"file_offset\":" << section.offset
        << ",\"section_size\":" << section.size << ",\"magic\":28681,\"version_stamp\":"
        << header.version_stamp << ",\"tables\":[";
    bool comma = false;
    for (const auto& table : header.tables)
    {
        if (comma)
        {
            out << ',';
        }
        comma = true;
        out << "{\"name\":";
        json_detail::identity(out, table.name);
        out << ",\"count\":" << table.count << ",\"file_offset\":" << table.offset
            << ",\"stride\":";
        if (table.stride == 0)
        {
            out << "null";
        }
        else
        {
            out << table.stride;
        }
        out << ",\"bytes\":";
        if (table.name == "optimization")
        {
            out << "null";
        }
        else
        {
            out << table.bytes;
        }
        out << '}';
    }
    out << "]}\n";
}

// These are partial field interpretations plus lossless record bytes;
// neither symbol relationships nor procedure ownership is inferred.
inline void write_mdebug_procedure_json(std::ostream& out, const c_mdebug& debug,
    std::size_t section_index, std::size_t index)
{
    const auto p = debug.procedure(index);
    const auto raw = debug.procedure_bytes(index);
    if (!p || !raw)
    {
        out.setstate(std::ios::failbit);
        return;
    }
    const auto& table = debug.header().tables[static_cast<unsigned>(e_mdebug_table::procedures)];
    json_detail::begin(out, "mdebug_procedure");
    out << ",\"section_index\":" << section_index << ",\"index\":" << index
        << ",\"file_offset\":" << (std::uint64_t{table.offset} + index * table.stride)
        << ",\"address_raw\":" << p->address << ",\"symbol_index_raw\":" << p->symbol_index
        << ",\"frame_size_raw\":" << p->frame_size_raw
        << ",\"frame_register_raw\":" << p->frame_register_raw
        << ",\"return_register_raw\":" << p->return_register_raw << ",\"record_hex\":";
    json_detail::bytes_hex(out, *raw);
    out << "}\n";
}

inline void write_mdebug_symbol_json(std::ostream& out, const c_mdebug& debug,
    std::size_t section_index, bool external, std::size_t index)
{
    const auto s = debug.symbol(external, index);
    const auto raw = debug.symbol_bytes(external, index);
    if (!s || !raw)
    {
        out.setstate(std::ios::failbit);
        return;
    }
    const auto& table = debug.header().tables[static_cast<unsigned>(
        external ? e_mdebug_table::externals : e_mdebug_table::locals)];
    json_detail::begin(out, "mdebug_symbol");
    out << ",\"section_index\":" << section_index << ",\"table\":\""
        << (external ? "externals" : "locals") << "\",\"index\":" << index
        << ",\"file_offset\":" << (std::uint64_t{table.offset} + index * table.stride)
        << ",\"string_offset_raw\":" << s->string_offset << ",\"value_raw\":" << s->value
        << ",\"bits_raw\":" << s->bits << ",\"type\":" << s->type()
        << ",\"storage_class\":" << s->storage_class()
        << ",\"index_raw\":" << s->index() << ",\"stabs_code\":";
    if (const auto code = s->stabs_code())
    {
        out << *code;
    }
    else
    {
        out << "null";
    }
    out << ",\"record_hex\":";
    json_detail::bytes_hex(out, *raw);
    out << "}\n";
}

inline void write_mdebug_summary_json(std::ostream& out, std::size_t sections,
    std::size_t procedures, std::size_t locals, std::size_t externals)
{
    json_detail::begin(out, "mdebug_summary");
    out << ",\"sections\":" << sections << ",\"procedures\":" << procedures
        << ",\"locals\":" << locals << ",\"externals\":" << externals << "}\n";
}

inline void write_dvp_table_json(std::ostream& out, std::size_t index,
    const s_section& table, std::size_t count)
{
    json_detail::begin(out, "dvp_overlay_table");
    out << ",\"section_index\":" << index << ",\"file_offset\":" << table.offset
        << ",\"size\":" << table.size << ",\"records\":" << count << "}\n";
}

inline void write_dvp_overlay_json(std::ostream& out, const s_dvp_overlay& record,
    std::size_t table_index, std::size_t index, const s_section& table,
    std::optional<std::size_t> strings_index, std::optional<std::string_view> name,
    std::string_view mapping_status, const std::optional<s_dvp_payload>& payload)
{
    json_detail::begin(out, "dvp_overlay_record");
    out << ",\"section_index\":" << table_index << ",\"index\":" << index
        << ",\"file_offset\":" << (std::uint64_t{table.offset} + index * dvp_overlay_record_size)
        << ",\"name_reference\":" << record.name_reference << ",\"lma_raw\":" << record.lma
        << ",\"vma_raw\":" << record.vma << ",\"strings_section\":";
    if (strings_index)
    {
        out << *strings_index;
    }
    else
    {
        out << "null";
    }
    out << ",\"name_hex\":";
    if (name)
    {
        json_detail::name_hex(out, *name);
    }
    else
    {
        out << "null";
    }
    out << ",\"mapping_status\":";
    json_detail::identity(out, mapping_status);
    out << ",\"payload\":";
    if (payload)
    {
        out << "{\"shadow_section\":" << payload->shadow_index
            << ",\"load_segment\":" << payload->program_index
            << ",\"file_offset\":" << payload->file_offset << ",\"size\":" << payload->bytes.size() << '}';
    }
    else
    {
        out << "null";
    }
    out << "}\n";
}

inline void write_dvp_summary_json(std::ostream& out, std::size_t tables,
    std::size_t records, std::size_t mapped)
{
    json_detail::begin(out, "dvp_overlay_summary");
    out << ",\"tables\":" << tables << ",\"records\":" << records
        << ",\"mapped\":" << mapped << ",\"unresolved\":" << records - mapped << "}\n";
}
}
