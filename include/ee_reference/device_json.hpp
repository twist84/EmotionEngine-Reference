#pragma once

#include <ee_reference/device_streams.hpp>
#include <ee_reference/version.hpp>

#include <ostream>

namespace ee_reference::devices
{
namespace json_detail
{
inline void boolean(std::ostream& out, bool value)
{
    out << (value ? "true" : "false");
}

inline void hex64(std::ostream& out, std::uint64_t value)
{
    constexpr char digits[] = "0123456789abcdef";
    out << "\"0x";
    for (unsigned i = 16; i > 0; --i)
    {
        out.put(digits[(value >> ((i - 1) * 4)) & 15u]);
    }
    out.put('"');
}

// Names in the generated device tables are ASCII identifiers.
inline void name(std::ostream& out, std::string_view value)
{
    out << '"';
    for (const unsigned char ch : value)
    {
        if (ch == '"' || ch == '\\')
        {
            out.put('\\');
            out.put(static_cast<char>(ch));
        }
        else if (ch < 32)
        {
            constexpr char digits[] = "0123456789abcdef";
            out << "\\u00" << digits[ch >> 4] << digits[ch & 15u];
        }
        else
        {
            out.put(static_cast<char>(ch));
        }
    }
    out.put('"');
}

template<typename t_record>
inline void record_name(std::ostream& out, const t_record* record)
{
    if (record)
    {
        name(out, record->name);
    }
    else
    {
        out << "null";
    }
}

inline void begin(std::ostream& out, std::string_view kind)
{
    out << std::dec << std::noshowpos << "{\"kind\":";
    name(out, kind);
    out << ",\"interchange_version\":" << interchange_version
        << ",\"evidence\":\"reference_model\"";
}

inline void raw128(std::ostream& out, s_u128 raw)
{
    out << ",\"raw_low\":";
    hex64(out, raw.low);
    out << ",\"raw_high\":";
    hex64(out, raw.high);
}

inline void dma_fields(std::ostream& out, const s_dma_tag& tag)
{
    raw128(out, tag.raw);
    out << ",\"id\":" << tag.id << ",\"name\":";
    record_name(out, tag.kind());
    out << ",\"qwc\":" << tag.qwc << ",\"pce\":" << tag.pce
        << ",\"address\":" << tag.address << ",\"irq\":";
    boolean(out, tag.irq);
    out << ",\"spr\":";
    boolean(out, tag.spr);
    out << ",\"pinned_vif1_chain_supported\":";
    if (const auto* kind = tag.kind())
    {
        boolean(out, kind->pinned_vif1_chain_supported);
    }
    else
    {
        out << "null";
    }
}

inline void cycle(std::ostream& out, std::optional<s_vif_cycle> state)
{
    if (state)
    {
        out << "{\"cl\":" << state->cl << ",\"wl\":" << state->wl << '}';
    }
    else
    {
        out << "null";
    }
}

inline void vif_fields(std::ostream& out, s_vif_code code, std::optional<s_vif_cycle> state)
{
    out << ",\"raw\":" << code.raw << ",\"command\":" << code.command
        << ",\"num\":" << code.num << ",\"immediate\":" << code.immediate << ",\"irq\":";
    boolean(out, code.irq);
    out << ",\"name\":";
    if (code.is_unpack())
    {
        name(out, "UNPACK");
    }
    else
    {
        record_name(out, code.kind());
    }
    out << ",\"unpack\":";
    if (const auto* format = code.unpack())
    {
        out << "{\"id\":" << format->id << ",\"name\":";
        name(out, format->name);
        out << ",\"source_bytes\":" << format->source_bytes << ",\"defined_in_peer\":";
        boolean(out, format->defined_in_peer);
        out << '}';
    }
    else
    {
        out << "null";
    }
    out << ",\"cycle\":";
    cycle(out, state);
    out << ",\"payload\":";
    if (const auto payload = vif_payload(code, state))
    {
        out << "{\"words\":" << payload->words << ",\"consumed_vectors\":"
            << payload->consumed_vectors << '}';
    }
    else
    {
        out << "null";
    }
}

inline void gif_fields(std::ostream& out, const s_gif_tag& tag)
{
    raw128(out, tag.raw);
    out << ",\"flg\":" << tag.flg << ",\"name\":";
    record_name(out, tag.kind());
    out << ",\"nloop\":" << tag.nloop << ",\"prim\":" << tag.prim
        << ",\"nreg_raw\":" << tag.nreg_raw << ",\"nreg\":" << tag.nreg()
        << ",\"eop\":";
    boolean(out, tag.eop);
    out << ",\"pre\":";
    boolean(out, tag.pre);
    out << ",\"payload_qwords\":";
    if (const auto count = gif_payload_qwords(tag))
    {
        out << *count;
    }
    else
    {
        out << "null";
    }
    out << ",\"descriptors\":[";
    if (tag.flg < 2)
    {
        for (unsigned i = 0; i < tag.nreg() && i < 16; ++i)
        {
            if (i != 0)
            {
                out << ',';
            }
            out << *tag.descriptor(i);
        }
    }
    out << ']';
}
}

inline void write_dma_tag_json(std::ostream& out, const s_dma_tag& tag)
{
    json_detail::begin(out, "dma_tag");
    json_detail::dma_fields(out, tag);
    out << "}\n";
}

inline void write_dma_entry_json(std::ostream& out, const s_dma_capture_entry& entry,
    std::uint32_t base, bool tie)
{
    json_detail::begin(out, "dma_chain_entry");
    json_detail::dma_fields(out, entry.tag);
    out << ",\"capture_base\":" << base << ",\"tadr\":" << entry.tadr
        << ",\"tag_offset\":" << (std::uint64_t{entry.tadr} - base)
        << ",\"payload_address\":" << entry.step.payload_address << ",\"payload_size\":"
        << entry.payload_size << ",\"payload_offset\":";
    if (entry.payload_size != 0)
    {
        out << entry.payload_offset;
    }
    else
    {
        out << "null";
    }
    out << ",\"next_tag\":";
    if (entry.step.next_tag)
    {
        out << *entry.step.next_tag;
    }
    else
    {
        out << "null";
    }
    out << ",\"tie\":";
    json_detail::boolean(out, tie);
    out << ",\"terminal\":";
    json_detail::boolean(out, entry.step.terminal);
    out << ",\"stall_control\":";
    json_detail::boolean(out, entry.step.stall_control);
    out << ",\"return_stack\":[";
    for (unsigned i = 0; i < entry.step.stack.size && i < entry.step.stack.addresses.size(); ++i)
    {
        if (i != 0)
        {
            out << ',';
        }
        out << entry.step.stack.addresses[i];
    }
    out << "]}\n";
}

inline void write_vif_code_json(std::ostream& out, s_vif_code code,
    std::optional<s_vif_cycle> cycle = {})
{
    json_detail::begin(out, "vif_code");
    json_detail::vif_fields(out, code, cycle);
    out << "}\n";
}

inline void write_vif_entry_json(std::ostream& out, const s_vif_stream_entry& entry,
    std::optional<s_vif_cycle> initial_cycle = {})
{
    json_detail::begin(out, "vif_stream_entry");
    json_detail::vif_fields(out, entry.code, initial_cycle);
    out << ",\"offset\":" << entry.offset << ",\"next_offset\":" << entry.next_offset
        << ",\"next_cycle\":";
    json_detail::cycle(out, entry.next_cycle);
    out << "}\n";
}

inline void write_gif_tag_json(std::ostream& out, const s_gif_tag& tag)
{
    json_detail::begin(out, "gif_tag");
    json_detail::gif_fields(out, tag);
    out << "}\n";
}

inline void write_gif_entry_json(std::ostream& out, const s_gif_stream_entry& entry)
{
    json_detail::begin(out, "gif_stream_entry");
    json_detail::gif_fields(out, entry.tag);
    out << ",\"offset\":" << entry.offset << ",\"next_offset\":" << entry.next_offset << "}\n";
}

inline void write_stream_summary_json(std::ostream& out, std::string_view stream, std::size_t entries)
{
    json_detail::begin(out, "device_stream_summary");
    out << ",\"stream\":";
    json_detail::name(out, stream);
    out << ",\"entries\":" << entries << "}\n";
}
}
