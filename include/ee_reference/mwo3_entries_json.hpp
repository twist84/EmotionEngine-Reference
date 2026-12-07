#pragma once

#include <ee_reference/mwo3_entries.hpp>
#include <ee_reference/elf_json.hpp>

namespace ee_reference::elf
{
inline bool write_mwo3_entries_json(std::ostream& out,const s_mwo3_entries& report)
{
    out << std::dec << std::noshowpos
        << "{\"kind\":\"mwo3_entry_observations\",\"interchange_version\":" << interchange_version
        << ",\"profile\":\"ps2kit_mwo3_header_inclusive_observation\""
        << ",\"number\":" << report.number << ",\"load\":" << report.load
        << ",\"text_begin\":" << report.text_begin << ",\"text_end\":" << report.text_end
        << ",\"text_words\":" << report.text_words << ",\"data_words\":" << report.data_words
        << ",\"data_tail_bytes\":" << report.data_tail_bytes << ",\"external_count\":" << report.external_count
        << ",\"observations\":[";
    bool comma=false;
    for (const auto& item : report.observations)
    {
        if (comma)
        {
            out << ',';
        }
        comma=true;
        using k=e_mwo3_entry_kind;
        const char* kind=item.kind==k::leading_code?"leading_code":
            item.kind==k::direct_jal?"direct_jal":item.kind==k::frame_after_return?"frame_after_return":
            item.kind==k::text_word?"text_word":item.kind==k::data_word?"data_word":"external_reference";
        out << "{\"evidence\":\"" << kind << "\",\"target\":" << item.target
            << ",\"target_word\":" << item.target_word << ",\"source_file_offset\":";
        if (item.source_file_offset) { out << *item.source_file_offset; } else { out << "null"; }
        out << ",\"source_word\":";
        if (item.source_word) { out << *item.source_word; } else { out << "null"; }
        out << ",\"external_key_decimal\":";
        if (item.external_key) { out << '"' << *item.external_key << '"'; } else { out << "null"; }
        out << '}';
    }
    out << "]}\n";
    return static_cast<bool>(out);
}
}
