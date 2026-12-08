#pragma once

#include <ee_reference/linked_eh_frame.hpp>
#include <ee_reference/elf_json.hpp>

#include <ostream>

namespace ee_reference::elf
{
namespace eh_frame_json_detail
{
constexpr std::string_view profile_name(e_r5900_profile value)
{
    switch (value)
    {
    case e_r5900_profile::other: return "other";
    case e_r5900_profile::eabi64_executable: return "eabi64_executable";
    case e_r5900_profile::abi2_executable: return "abi2_executable";
    }
    return "unknown";
}

constexpr std::string_view state_name(e_linked_eh_frame_state value)
{
    switch (value)
    {
    case e_linked_eh_frame_state::observed: return "observed";
    case e_linked_eh_frame_state::missing_section: return "missing_section";
    case e_linked_eh_frame_state::unavailable_names: return "unavailable_names";
    }
    return "unknown";
}

constexpr std::string_view scope_name(e_frame_section_scope value)
{
    switch (value)
    {
    case e_frame_section_scope::no_overlap: return "no_overlap";
    case e_frame_section_scope::partial_overlap: return "partial_overlap";
    case e_frame_section_scope::multiple_overlaps: return "multiple_overlaps";
    case e_frame_section_scope::ee_text_hint: return "ee_text_hint";
    case e_frame_section_scope::vu_text_hint: return "vu_text_hint";
    case e_frame_section_scope::dvp_hint: return "dvp_hint";
    case e_frame_section_scope::other_executable_section: return "other_executable_section";
    case e_frame_section_scope::unverified_section: return "unverified_section";
    }
    return "unknown";
}

constexpr std::string_view augmentation_name(e_eh_augmentation value)
{
    switch (value)
    {
    case e_eh_augmentation::none: return "none";
    case e_eh_augmentation::z_r: return "z_r";
    case e_eh_augmentation::z_plr: return "z_plr";
    }
    return "unknown";
}

constexpr std::string_view mapping_name(analysis::e_mapping_error value)
{
    switch (value)
    {
    case analysis::e_mapping_error::unsupported_file: return "unsupported_file";
    case analysis::e_mapping_error::invalid_range: return "invalid_range";
    case analysis::e_mapping_error::ambiguous: return "ambiguous";
    case analysis::e_mapping_error::not_executable: return "not_executable";
    case analysis::e_mapping_error::not_file_backed: return "not_file_backed";
    }
    return "unknown";
}

constexpr std::string_view linked_error_name(e_linked_eh_frame_error value)
{
    switch (value)
    {
    case e_linked_eh_frame_error::unsupported_profile: return "unsupported_profile";
    case e_linked_eh_frame_error::section_name: return "section_name";
    case e_linked_eh_frame_error::duplicate_section: return "duplicate_section";
    case e_linked_eh_frame_error::invalid_section: return "invalid_section";
    case e_linked_eh_frame_error::section_mapping: return "section_mapping";
    case e_linked_eh_frame_error::offset_mismatch: return "offset_mismatch";
    case e_linked_eh_frame_error::targeted_relocation: return "targeted_relocation";
    case e_linked_eh_frame_error::frame_parse: return "frame_parse";
    case e_linked_eh_frame_error::work_limit: return "work_limit";
    }
    return "unknown";
}

constexpr std::string_view frame_error_name(e_eh_frame_error value)
{
    switch (value)
    {
    case e_eh_frame_error::section_limit: return "section_limit";
    case e_eh_frame_error::record_limit: return "record_limit";
    case e_eh_frame_error::bad_coordinates: return "bad_coordinates";
    case e_eh_frame_error::truncated: return "truncated";
    case e_eh_frame_error::bad_record: return "bad_record";
    case e_eh_frame_error::unsupported_length: return "unsupported_length";
    case e_eh_frame_error::unsupported_version: return "unsupported_version";
    case e_eh_frame_error::unsupported_augmentation: return "unsupported_augmentation";
    case e_eh_frame_error::unsupported_encoding: return "unsupported_encoding";
    case e_eh_frame_error::bad_leb: return "bad_leb";
    case e_eh_frame_error::bad_cie_reference: return "bad_cie_reference";
    case e_eh_frame_error::bad_range: return "bad_range";
    }
    return "unknown";
}

template<typename t_value>
inline void optional_number(std::ostream& out, const std::optional<t_value>& value)
{
    if (value)
    {
        out << *value;
    }
    else
    {
        out << "null";
    }
}

inline void optional_offset(std::ostream& out, const std::optional<std::uint64_t>& value)
{
    if (value)
    {
        out << '"' << *value << '"';
    }
    else
    {
        out << "null";
    }
}
}

// The report has bounded arrays from observe_linked_eh_frame. All fields
// remain observations, not inferred function ownership.
inline bool write_linked_eh_frame_json(std::ostream& out,
    const s_linked_eh_frame_observations& report)
{
    using namespace eh_frame_json_detail;
    json_detail::begin(out, "ee_linked_eh_frame");
    out << ",\"coordinate_space\":\"linked_virtual_bytes\",\"state\":";
    json_detail::identity(out, state_name(report.state));
    out << ",\"profile\":{\"kind\":";
    json_detail::identity(out, profile_name(report.profile.profile));
    out << ",\"raw_flags\":" << report.profile.raw_flags
        << ",\"isa_field\":" << report.profile.isa_field
        << ",\"machine_field\":" << report.profile.machine_field
        << ",\"abi_field\":" << report.profile.abi_field
        << ",\"link_flags\":" << report.profile.link_flags
        << ",\"remaining_flags\":" << report.profile.remaining_flags
        << ",\"abi2\":" << (report.profile.abi2 ? "true" : "false")
        << ",\"r5900_machine\":" << (report.profile.r5900_machine ? "true" : "false")
        << "},\"section_index\":";
    optional_number(out, report.section_index);
    out << ",\"program_index\":";
    optional_number(out, report.program_index);
    out << ",\"work_consumed\":" << report.work_consumed << ",\"frame\":";
    if (!report.frame)
    {
        out << "null";
    }
    else
    {
        const auto& frame = *report.frame;
        out << "{\"section_address\":" << frame.section_address
            << ",\"section_file_offset\":\"" << frame.section_file_offset
            << "\",\"section_size\":" << frame.section_size
            << ",\"terminator_offset\":";
        optional_number(out, frame.terminator_offset);
        out << ",\"uninterpreted_trailing_bytes\":" << frame.uninterpreted_trailing_bytes
            << ",\"cies\":[";
        bool first = true;
        for (const auto& row : frame.cies)
        {
            if (!first)
            {
                out << ',';
            }
            first = false;
            out << "{\"record_offset\":" << row.record_offset
                << ",\"record_size\":" << row.record_size
                << ",\"instructions_offset\":" << row.instructions_offset
                << ",\"instructions_size\":" << row.instructions_size
                << ",\"code_alignment\":" << row.code_alignment
                << ",\"data_alignment\":" << row.data_alignment
                << ",\"return_register\":" << static_cast<unsigned>(row.return_register)
                << ",\"encoding\":" << static_cast<unsigned>(row.encoding)
                << ",\"augmentation\":";
            json_detail::identity(out, augmentation_name(row.augmentation));
            out << ",\"raw_personality\":";
            optional_number(out, row.raw_personality);
            out << '}';
        }
        out << "],\"fdes\":[";
        first = true;
        for (const auto& row : frame.fdes)
        {
            if (!first)
            {
                out << ',';
            }
            first = false;
            out << "{\"record_offset\":" << row.record_offset
                << ",\"record_size\":" << row.record_size
                << ",\"cie_offset\":" << row.cie_offset
                << ",\"location_offset\":" << row.location_offset
                << ",\"range_offset\":" << row.range_offset
                << ",\"instructions_offset\":" << row.instructions_offset
                << ",\"instructions_size\":" << row.instructions_size
                << ",\"raw_cie_pointer\":" << row.raw_cie_pointer
                << ",\"raw_location\":" << row.raw_location
                << ",\"raw_range\":" << row.raw_range
                << ",\"encoding\":" << static_cast<unsigned>(row.encoding)
                << ",\"start\":" << row.start << ",\"end\":" << row.end
                << ",\"raw_lsda\":";
            optional_number(out, row.raw_lsda);
            out << '}';
        }
        out << "]}";
    }
    out << ",\"mappings\":[";
    bool first_mapping = true;
    for (const auto& row : report.mappings)
    {
        if (!first_mapping)
        {
            out << ',';
        }
        first_mapping = false;
        out << "{\"fde_index\":" << row.fde_index << ",\"mapping_error\":";
        if (row.mapping_error)
        {
            json_detail::identity(out, mapping_name(*row.mapping_error));
        }
        else
        {
            out << "null";
        }
        out << ",\"program_index\":";
        optional_number(out, row.program_index);
        out << ",\"file_offset\":";
        optional_offset(out, row.file_offset);
        out << ",\"section_scope\":";
        json_detail::identity(out, scope_name(row.section_scope));
        out << ",\"section_index\":";
        optional_number(out, row.section_index);
        out << '}';
    }
    out << "]}\n";
    return static_cast<bool>(out);
}

inline void write_linked_eh_frame_diagnostic(std::ostream& out,
    const s_linked_eh_frame_error& error)
{
    using namespace eh_frame_json_detail;
    out << "error: linked eh_frame " << linked_error_name(error.code);
    if (error.section_index)
    {
        out << " section=" << *error.section_index;
    }
    if (error.name_error)
    {
        out << " name_error=" << error_name(error.name_error->code);
    }
    if (error.mapping_error)
    {
        out << " mapping_error=" << mapping_name(*error.mapping_error);
    }
    if (error.frame_error)
    {
        out << " frame_error=" << frame_error_name(error.frame_error->code)
            << " section_offset=" << error.frame_error->section_offset;
    }
    out << '\n';
}
}
