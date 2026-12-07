#pragma once

#include <ee_reference/mwo_header.hpp>
#include <ee_reference/elf_json.hpp>

namespace ee_reference::elf
{
inline bool write_mwo_header_json(std::ostream& out,const s_mwo_header_observation& h)
{
    const char* extent = h.extent == e_mwo_payload_extent::shorter ? "shorter" :
        h.extent == e_mwo_payload_extent::equal ? "equal" : "longer";
    out << std::dec << std::noshowpos
        << "{\"kind\":\"mwo_header_observation\",\"interchange_version\":" << interchange_version
        << ",\"version_raw\":" << static_cast<unsigned>(h.version_raw)
        << ",\"number\":" << h.number << ",\"load\":" << h.load
        << ",\"text_size\":" << h.text_size << ",\"data_size\":" << h.data_size
        << ",\"bss_size\":" << h.bss_size << ",\"word_18\":" << h.word_18
        << ",\"word_1c\":" << h.word_1c << ",\"raw_header_hex\":\"";
    for (const auto byte : h.raw_header)
    {
        json_detail::byte_hex(out,byte);
    }
    // String for arbitrary host-size file extent; header-derived sums
    // remain exact within the JSON integer safe range.
    out << "\",\"file_size_decimal\":\"" << h.file_size
        << "\",\"candidate_file_size\":" << h.candidate_file_size
        << ",\"candidate_payload_extent\":\"" << extent
        << "\",\"selected_interpretation\":null,\"hypotheses\":{"
        << "\"ps2kit_mwo3\":{\"version_matches\":" << (h.version_raw == '3' ? "true" : "false")
        << ",\"bss_start_raw\":" << h.word_18 << ",\"bss_start_repeat_raw\":" << h.word_1c
        << ",\"equal_words\":" << (h.word_18 == h.word_1c ? "true" : "false")
        << "},\"decompedia_report\":{\"initializer_start_raw\":" << h.word_18
        << ",\"initializer_end_raw\":" << h.word_1c
        << ",\"ordered\":" << (h.initializer_ordered() ? "true" : "false")
        << ",\"numeric_extent\":";
    if (const auto size = h.initializer_extent())
    {
        out << *size;
    }
    else
    {
        out << "null";
    }
    out << "}}}\n";
    return static_cast<bool>(out);
}
}
