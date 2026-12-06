#pragma once

#include <ee_reference/devices.hpp>

namespace ee_reference::devices
{
enum class e_stream_error { end, unaligned, truncated_tag, unknown_payload, truncated_payload };

constexpr std::string_view stream_error_name(e_stream_error error)
{
    switch (error)
    {
    case e_stream_error::end: return "end of stream";
    case e_stream_error::unaligned: return "unaligned stream offset";
    case e_stream_error::truncated_tag: return "truncated command or tag";
    case e_stream_error::unknown_payload: return "unknown payload length or missing cycle state";
    case e_stream_error::truncated_payload: return "truncated payload";
    }
    return "unknown stream error";
}

namespace detail
{
// Call only on a validated enclosing range.
constexpr std::uint32_t stream_u32(std::span<const std::uint8_t> bytes, std::size_t offset)
{
    return std::uint32_t{bytes[offset]} |
        (std::uint32_t{bytes[offset + 1]} << 8) |
        (std::uint32_t{bytes[offset + 2]} << 16) |
        (std::uint32_t{bytes[offset + 3]} << 24);
}

constexpr std::uint64_t stream_u64(std::span<const std::uint8_t> bytes, std::size_t offset)
{
    return std::uint64_t{stream_u32(bytes, offset)} |
        (std::uint64_t{stream_u32(bytes, offset + 4)} << 32);
}
}

struct s_vif_stream_entry
{
    std::size_t offset, next_offset;
    s_vif_code code;
    s_vif_payload payload;
    std::optional<s_vif_cycle> next_cycle;
};

// Frame a contiguous little-endian VIF stream, not a DMA stream.
// Initial cycle state is unknown unless explicitly supplied by the caller.
// No cursor advance is returned on an incomplete/unknown command.
constexpr std::expected<s_vif_stream_entry, e_stream_error> read_vif_entry(
    std::span<const std::uint8_t> bytes, std::size_t offset,
    std::optional<s_vif_cycle> cycle = {})
{
    if (offset % 4u != 0)
    {
        return std::unexpected(e_stream_error::unaligned);
    }
    if (offset == bytes.size())
    {
        return std::unexpected(e_stream_error::end);
    }
    if (offset > bytes.size() || bytes.size() - offset < 4)
    {
        return std::unexpected(e_stream_error::truncated_tag);
    }
    const auto code = decode_vif(detail::stream_u32(bytes, offset));
    const auto payload = vif_payload(code, cycle);
    if (!payload)
    {
        return std::unexpected(e_stream_error::unknown_payload);
    }
    const std::size_t start = offset + 4;
    if (payload->words > (bytes.size() - start) / 4)
    {
        return std::unexpected(e_stream_error::truncated_payload);
    }
    if (code.command == 1)
    {
        cycle = s_vif_cycle{code.immediate & 255u, code.immediate >> 8};
    }
    return s_vif_stream_entry{offset, start + std::size_t{payload->words} * 4,
        code, *payload, cycle};
}

struct s_gif_stream_entry
{
    std::size_t offset, next_offset;
    s_gif_tag tag;
    unsigned payload_qwords;
};

// Frame one GIFtag and its payload. EOP is preserved, not a DMA-end signal.
// The caller decides whether to continue into the next packet.
constexpr std::expected<s_gif_stream_entry, e_stream_error> read_gif_entry(
    std::span<const std::uint8_t> bytes, std::size_t offset)
{
    if (offset % 16u != 0)
    {
        return std::unexpected(e_stream_error::unaligned);
    }
    if (offset == bytes.size())
    {
        return std::unexpected(e_stream_error::end);
    }
    if (offset > bytes.size() || bytes.size() - offset < 16)
    {
        return std::unexpected(e_stream_error::truncated_tag);
    }
    const auto tag = decode_gif({detail::stream_u64(bytes, offset), detail::stream_u64(bytes, offset + 8)});
    const auto count = gif_payload_qwords(tag);
    if (!count)
    {
        return std::unexpected(e_stream_error::unknown_payload);
    }
    const std::size_t start = offset + 16;
    if (*count > (bytes.size() - start) / 16)
    {
        return std::unexpected(e_stream_error::truncated_payload);
    }
    return s_gif_stream_entry{offset, start + std::size_t{*count} * 16, tag, *count};
}

enum class e_dma_capture_error { invalid_range, tag_outside_range, invalid_step, payload_outside_range };

struct s_dma_capture_error
{
    e_dma_capture_error code;
    std::optional<e_dma_error> step_error;
};

struct s_dma_capture_entry
{
    std::uint32_t tadr;
    s_dma_tag tag;
    s_dma_step step;
    std::size_t payload_offset;
    std::size_t payload_size;
};

constexpr std::optional<std::size_t> capture_offset(std::span<const std::uint8_t> bytes,
    std::uint32_t base, std::uint32_t address, std::uint64_t length)
{
    if (address < base)
    {
        return std::nullopt;
    }
    const std::uint64_t offset = std::uint64_t{address} - base;
    if (offset > bytes.size() || length > bytes.size() - offset)
    {
        return std::nullopt;
    }
    return static_cast<std::size_t>(offset);
}

// A single immutable flat capture, no address translation or scratchpad mapping.
// External payloads must also be in the supplied range. REFS is identified
// as stall-controlled but no stall is simulated.
constexpr std::expected<s_dma_capture_entry, s_dma_capture_error> read_dma_capture_entry(
    std::span<const std::uint8_t> bytes, std::uint32_t base, std::uint32_t tadr,
    s_dma_stack stack = {}, bool tie = false)
{
    if (bytes.size() > 0x100000000ULL - base)
    {
        return std::unexpected(s_dma_capture_error{e_dma_capture_error::invalid_range, {}});
    }
    const auto offset = capture_offset(bytes, base, tadr, 16);
    if (!offset)
    {
        return std::unexpected(s_dma_capture_error{e_dma_capture_error::tag_outside_range, {}});
    }
    const auto tag = decode_dma_tag({detail::stream_u64(bytes, *offset), detail::stream_u64(bytes, *offset + 8)});
    const auto step = dma_source_step(tag, tadr, stack, tie);
    if (!step)
    {
        return std::unexpected(s_dma_capture_error{e_dma_capture_error::invalid_step, step.error()});
    }
    const std::uint64_t size = std::uint64_t{tag.qwc} * 16;
    // Zero QWC does not dereference a payload address.
    const auto payload = size == 0 ? std::optional<std::size_t>{0} :
        capture_offset(bytes, base, step->payload_address, size);
    if (!payload)
    {
        return std::unexpected(s_dma_capture_error{e_dma_capture_error::payload_outside_range, {}});
    }
    return s_dma_capture_entry{tadr, tag, *step, *payload, static_cast<std::size_t>(size)};
}

constexpr std::string_view dma_capture_error_name(e_dma_capture_error error)
{
    switch (error)
    {
    case e_dma_capture_error::invalid_range: return "capture range overflows address space";
    case e_dma_capture_error::tag_outside_range: return "tag outside capture";
    case e_dma_capture_error::invalid_step: return "unsupported or invalid DMA step";
    case e_dma_capture_error::payload_outside_range: return "payload outside capture";
    }
    return "unknown capture error";
}

constexpr std::string_view dma_error_name(e_dma_error error)
{
    switch (error)
    {
    case e_dma_error::invalid_tag: return "invalid tag";
    case e_dma_error::unaligned: return "unaligned DMA address";
    case e_dma_error::overflow: return "address overflow";
    case e_dma_error::scratchpad_unmodelled: return "scratchpad mapping unavailable";
    case e_dma_error::stack_overflow: return "CALL stack overflow";
    case e_dma_error::invalid_stack: return "invalid CALL stack";
    }
    return "unknown DMA error";
}
}
