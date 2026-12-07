#pragma once

#include <ee_reference/mwo3.hpp>
#include <ee_reference/elf_json.hpp>

namespace ee_reference::elf
{
inline bool write_mwo3_json(std::ostream& out,const s_mwo3_image& image)
{
    const auto& h = image.header;
    const auto p = image.placement();
    const auto bytes_hex = [&](std::span<const std::uint8_t> bytes)
    {
        out.put('"');
        for (const auto byte : bytes)
        {
            json_detail::byte_hex(out,byte);
        }
        out.put('"');
    };
    const auto range = [&](s_mwo3_range value)
    {
        out << "{\"begin\":" << value.begin << ",\"end\":" << value.end << '}';
    };
    const auto boolean = [&](bool value) { out << (value ? "true" : "false"); };
    out << std::dec << std::noshowpos
        << "{\"kind\":\"mwo3_overlay\",\"interchange_version\":" << interchange_version
        << ",\"profile\":\"ps2kit_mwo3_header_inclusive_observation\""
        << ",\"number\":" << h.number << ",\"load\":" << h.load
        << ",\"text_size\":" << h.text_size << ",\"data_size\":" << h.data_size
        << ",\"bss_size\":" << h.bss_size << ",\"bss_start\":" << h.bss_start
        << ",\"bss_start_repeat\":" << h.bss_start_repeat << ",\"raw_name_hex\":";
    bytes_hex(image.raw_name);
    out << ",\"name_hex\":";
    bytes_hex(image.name_bytes());
    out << ",\"file_ranges\":{\"header\":[0,64],\"text\":[64,"
        << mwo3_header_size + std::uint64_t{h.text_size} << "],\"data\":["
        << mwo3_header_size + std::uint64_t{h.text_size} << ','
        << mwo3_header_size + std::uint64_t{h.text_size} + h.data_size << "]}"
        << ",\"candidate_placement\":{\"header\":";
    range(p.header);
    out << ",\"text\":";
    range(p.text);
    out << ",\"data\":";
    range(p.data);
    out << ",\"bss\":";
    range(p.bss);
    out << ",\"bss_starts_agree\":";
    boolean(p.bss_starts_agree);
    out << ",\"bss_aligned_128\":";
    boolean(p.bss_aligned_128);
    out << ",\"bss_after_image\":";
    boolean(p.bss_after_image);
    out << ",\"address_space_fits\":";
    boolean(p.address_space_fits);
    out << ",\"text_word_aligned\":";
    boolean(p.text_word_aligned);
    out << "}}\n";
    return static_cast<bool>(out);
}
}
