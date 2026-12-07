#pragma once

#include <ee_reference/toolchain_comments.hpp>
#include <ee_reference/elf_json.hpp>

namespace ee_reference::elf
{
inline bool write_toolchain_json(std::ostream& out,const s_toolchain_observations& result)
{
    out << std::dec << std::noshowpos
        << "{\"kind\":\"elf_toolchain_observations\",\"interchange_version\":" << interchange_version
        << ",\"compiler_version\":null,\"comment_sections\":" << result.comment_sections
        << ",\"named_main\":" << result.named_main
        << ",\"file_backed_wax\":" << result.file_backed_wax
        << ",\"unnamed_file_backed_wax\":" << result.unnamed_file_backed_wax
        << ",\"named_debug\":" << result.named_debug << ",\"named_mdebug\":" << result.named_mdebug
        << ",\"comments\":[";
    bool comma = false;
    for (const auto& c : result.comments)
    {
        if (comma)
        {
            out << ',';
        }
        comma = true;
        out << "{\"section_index\":" << c.section_index << ",\"file_offset\":" << c.file_offset
            << ",\"bytes_hex\":";
        json_detail::name_hex(out,c.bytes);
        out << ",\"terminated\":" << (c.terminated ? "true" : "false")
            << ",\"classification\":\""
            << (c.kind == e_comment_kind::mw_mips_marker ? "mw_mips_linker_marker_candidate" :
                c.kind == e_comment_kind::ps2_platform ? "ps2_platform_marker" : "other")
            << "\",\"marker_version_text\":";
        if (c.kind == e_comment_kind::mw_mips_marker)
        {
            json_detail::identity(out,c.version_text);
        }
        else
        {
            out << "null";
        }
        out << '}';
    }
    out << "]}\n";
    return static_cast<bool>(out);
}
}
