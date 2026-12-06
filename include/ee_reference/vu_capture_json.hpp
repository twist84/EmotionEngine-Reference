#pragma once

#include <ee_reference/device_json.hpp>
#include <ee_reference/vu_uploads.hpp>
#include <ee_reference/vutrace.hpp>

namespace ee_reference::devices
{
namespace json_detail
{
inline void mpg_image(std::ostream& out, const s_mpg_image& image)
{
    out << ",\"unit\":\"" << (image.unit == e_vu_unit::vu0 ? "vu0" : "vu1")
        << "\",\"slot_count\":" << image.slots.size()
        << ",\"commands\":" << image.commands << ",\"uploads\":" << image.uploads
        << ",\"written_pairs\":" << image.written_pairs << ",\"known_pairs\":" << image.known_pairs
        << ",\"overwritten_pairs\":" << image.overwritten_pairs
        << ",\"launch_markers\":" << image.launch_markers << ",\"sparse_fnv1a64\":";
    hex64(out, mpg_fingerprint(image));
    out << ",\"slots\":[";
    bool comma = false;
    for (std::size_t i = 0; i < image.slots.size(); ++i)
    {
        if (const auto& slot = image.slots[i])
        {
            if (comma)
            {
                out << ',';
            }
            comma = true;
            out << "{\"pc\":" << i * 8 << ",\"lower\":" << slot->lower
                << ",\"upper\":" << slot->upper << ",\"command_offset\":" << slot->command_offset
                << ",\"payload_offset\":" << slot->payload_offset << ",\"writes\":" << slot->writes << '}';
        }
    }
    out << ']';
}

inline void access(std::ostream& out, std::optional<s_vutrace_access> record)
{
    if (record)
    {
        out << "{\"address\":" << record->address << ",\"size\":" << record->size << '}';
    }
    else
    {
        out << "null";
    }
}
}

inline void write_mpg_image_json(std::ostream& out, const s_mpg_image& image)
{
    json_detail::begin(out, "static_mpg_image");
    json_detail::mpg_image(out, image);
    out << "}\n";
}

inline void write_mpg_launch_json(std::ostream& out, const s_mpg_launch& launch, const s_mpg_image& image)
{
    json_detail::begin(out, "static_mpg_launch");
    out << ",\"command_offset\":" << launch.command_offset << ",\"raw\":" << launch.code.raw
        << ",\"command\":" << launch.code.command << ",\"immediate\":" << launch.code.immediate
        << ",\"name\":";
    json_detail::record_name(out, launch.code.kind());
    out << ",\"candidate_pc\":";
    if (launch.candidate_pc)
    {
        out << *launch.candidate_pc << ",\"entry_known\":";
        json_detail::boolean(out, image.at_pc(*launch.candidate_pc) != nullptr);
    }
    else
    {
        out << "null,\"entry_known\":null";
    }
    json_detail::mpg_image(out, image);
    out << "}\n";
}

// Call only with a snapshot accepted by the reader. This is a summary,
// not a complete snapshot exchange or an instruction retirement event.
inline void write_vutrace_snapshot_json(std::ostream& out, const s_vutrace_snapshot& snapshot,
    std::optional<std::size_t> code_image_index = {})
{
    out << std::dec << std::noshowpos
        << "{\"kind\":\"vutrace_snapshot_summary\",\"interchange_version\":" << interchange_version
        << ",\"evidence\":\"trace_record\",\"trace_version\":3,\"unit\":\"vu1\""
        << ",\"index\":" << snapshot.index << ",\"packet_offset\":" << snapshot.packet_offset
        << ",\"pc\":" << snapshot.pc() << ",\"tpc_raw_low\":";
    json_detail::hex64(out, snapshot.registers[vutrace_tpc_index].low);
    out << ",\"tpc_raw_high\":";
    json_detail::hex64(out, snapshot.registers[vutrace_tpc_index].high);
    out << ",\"lower\":" << detail::stream_u32(snapshot.code, snapshot.pc())
        << ",\"upper\":" << detail::stream_u32(snapshot.code, snapshot.pc() + 4)
        << ",\"load\":";
    json_detail::access(out, snapshot.load);
    out << ",\"store\":";
    json_detail::access(out, snapshot.store);
    if (code_image_index)
    {
        out << ",\"code_image_index\":" << *code_image_index;
    }
    out << "}\n";
}

// Full code bytes only on a change, as a lossless optional trace stream.
inline void write_vutrace_code_json(std::ostream& out, const s_vutrace_snapshot& snapshot,
    std::size_t image_index)
{
    json_detail::begin(out, "vutrace_code_image");
    out << ",\"trace_version\":3,\"unit\":\"vu1\",\"image_index\":" << image_index
        << ",\"snapshot_index\":" << snapshot.index << ",\"code_hex\":\"";
    constexpr char digits[] = "0123456789abcdef";
    for (const auto byte : snapshot.code)
    {
        out << digits[byte >> 4] << digits[byte & 15u];
    }
    out << "\"}\n";
}
}
