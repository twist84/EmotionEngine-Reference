#pragma once

#include <ee_reference/elf_json.hpp>
#include <ee_reference/irx.hpp>
#include <ee_reference/erx.hpp>
#include <ee_reference/sony_relocations.hpp>

namespace ee_reference::elf
{
inline void write_erx_ranges_json(std::ostream& out, const s_erx_ranges& ranges,
    bool program, std::size_t index)
{
    json_detail::begin(out, "erx_range_observations");
    out << ",\"scope\":\"" << (program ? "program" : "section") << "\",\"index\":" << index;
    const auto write = [&](std::string_view name, const s_erx_range& range)
    {
        out << ",\"" << name << "\":{\"address_raw\":" << range.address << ",\"size\":" << range.size
            << ",\"status\":\"" << erx_range_status_name(range.status) << "\",\"section\":";
        if (range.section)
        {
            out << *range.section;
        }
        else
        {
            out << "null";
        }
        out << ",\"file_offset\":";
        if (range.file_offset)
        {
            out << *range.file_offset;
        }
        else
        {
            out << "null";
        }
        out << '}';
    };
    write("library", ranges.library);
    write("stub", ranges.stub);
    out << "}\n";
}

constexpr std::string_view irx_error_name(e_irx_error error)
{
    switch (error)
    {
    case e_irx_error::bad_header: return "bad_header";
    case e_irx_error::bad_name: return "bad_name";
    case e_irx_error::bad_stub: return "bad_stub";
    case e_irx_error::missing_terminator: return "missing_terminator";
    case e_irx_error::entry_limit: return "entry_limit";
    }
    return "unknown";
}

inline void write_irx_candidate_json(std::ostream& out, const s_irx_library& library,
    bool program, std::size_t range_index, std::uint32_t file_offset)
{
    json_detail::begin(out, "irx_library_candidate");
    const bool import = library.kind == e_irx_library_kind::import;
    out << ",\"scope\":\"" << (program ? "program" : "section")
        << "\",\"range_index\":" << range_index << ",\"file_offset\":" << file_offset
        << ",\"library_kind\":\"" << (import ? "import" : "export")
        << "\",\"magic\":" << (import ? irx_import_magic : irx_export_magic)
        << ",\"name_hex\":";
    json_detail::name_hex(out, library.name);
    out << ",\"next_raw\":" << library.next_raw << ",\"version\":" << library.version
        << ",\"mode\":" << library.mode << ",\"byte_size\":" << library.byte_size
        << ",\"entry_count\":" << library.entry_count << ",\"entries\":[";
    for (std::size_t i = 0; i < library.entry_count; ++i)
    {
        if (i != 0)
        {
            out << ',';
        }
        out << "{\"index\":" << i << ",\"file_offset\":"
            << (std::uint64_t{file_offset} + irx_library_header_size + i * (import ? 8u : 4u));
        if (import)
        {
            const auto stub = *library.import_stub(i);
            out << ",\"ordinal\":" << stub.ordinal << ",\"jump\":" << stub.jump
                << ",\"delay_word\":" << stub.delay_word;
        }
        else
        {
            out << ",\"ordinal\":" << i << ",\"address_raw\":" << *library.export_address(i);
        }
        out << '}';
    }
    out << "]}\n";
}

inline void write_irx_rejected_json(std::ostream& out, e_irx_error error, bool program,
    std::size_t range_index, std::uint32_t file_offset, std::uint32_t magic)
{
    json_detail::begin(out, "irx_library_rejected");
    out << ",\"scope\":\"" << (program ? "program" : "section")
        << "\",\"range_index\":" << range_index << ",\"file_offset\":" << file_offset
        << ",\"magic\":" << magic << ",\"reason\":";
    json_detail::identity(out, irx_error_name(error));
    out << "}\n";
}

inline void write_irx_summary_json(std::ostream& out, std::size_t candidates,
    std::size_t accepted, std::size_t entries)
{
    json_detail::begin(out, "irx_library_summary");
    out << ",\"candidates\":" << candidates << ",\"accepted\":" << accepted
        << ",\"rejected\":" << candidates - accepted << ",\"entries\":" << entries << "}\n";
}

inline void write_mhi16_chain_json(std::ostream& out, const s_mhi16_chain& chain,
    std::size_t relocation_section, std::size_t relocation_index,
    std::size_t target_section, const s_section& target)
{
    json_detail::begin(out, "sony_mhi16_chain");
    out << ",\"relocation_section\":" << relocation_section << ",\"relocation_index\":" << relocation_index
        << ",\"addend_index\":" << relocation_index + 1
        << ",\"target_section\":" << target_section << ",\"target_address\":" << target.addr
        << ",\"target_file_offset\":" << target.offset << ",\"first_address\":" << chain.pair.first_address
        << ",\"addend_raw\":" << chain.pair.addend_raw << ",\"links\":[";
    bool comma = false;
    for (const auto& link : chain.links)
    {
        if (comma)
        {
            out << ',';
        }
        comma = true;
        out << "{\"address\":" << link.address << ",\"word\":" << link.word
            << ",\"file_offset\":" << (std::uint64_t{target.offset} + link.address - target.addr)
            << ",\"step_words\":" << link.step_words << '}';
    }
    out << "]}\n";
}

inline void write_chain_summary_json(std::ostream& out, std::size_t chains, std::size_t links)
{
    json_detail::begin(out, "sony_chain_summary");
    out << ",\"chains\":" << chains << ",\"links\":" << links << "}\n";
}
}
