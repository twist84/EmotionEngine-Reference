#pragma once

#include <ee_reference/overlay_inventory.hpp>
#include <ee_reference/elf_json.hpp>

namespace ee_reference::analysis
{
inline bool write_overlay_inventory_json(std::ostream& out,const s_overlay_inventory& result)
{
    const auto boolean = [&](bool value) { out << (value ? "true" : "false"); };
    const auto range = [&](elf::s_mwo3_range r)
    {
        out << '[' << r.begin << ',' << r.end << ']';
    };
    out << std::dec << std::noshowpos
        << "{\"kind\":\"mwo3_overlay_inventory\",\"interchange_version\":" << interchange_version
        << ",\"profile\":\"ps2kit_mwo3_header_inclusive_observation\",\"instances\":[";
    for (std::size_t i = 0u; i < result.instances.size(); ++i)
    {
        const auto& a = result.instances[i];
        const auto& p = a.placement;
        if (i != 0u)
        {
            out << ',';
        }
        out << "{\"key\":\"" << a.key << "\",\"number\":" << a.header.number
            << ",\"load\":" << a.header.load << ",\"raw_name_hex\":\"";
        for (const auto byte : a.raw_name)
        {
            elf::json_detail::byte_hex(out,byte);
        }
        out << "\",\"bss_start_repeat\":" << a.header.bss_start_repeat << ",\"header\":";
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
        out << '}';
    }
    out << "],\"relations\":[";
    for (std::size_t i = 0u; i < result.relations.size(); ++i)
    {
        const auto& r = result.relations[i];
        if (i != 0u)
        {
            out << ',';
        }
        out << "{\"first\":" << r.first << ",\"second\":" << r.second << ",\"same_number\":";
        boolean(r.same_number);
        out << ",\"same_raw_name\":";
        boolean(r.same_raw_name);
        out << ",\"same_load\":";
        boolean(r.same_load);
        out << ",\"comparable_mask\":" << r.comparable_mask
            << ",\"overlap_mask\":" << r.overlap_mask << '}';
    }
    out << "]}\n";
    return static_cast<bool>(out);
}
}
