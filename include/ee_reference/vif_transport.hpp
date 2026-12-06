#pragma once

#include <ee_reference/vif_execution.hpp>

namespace ee_reference::devices
{
struct s_vif_transport_frame
{
    std::uint64_t stream_offset;
    std::uint32_t raw;
    std::size_t bytes;
};

enum class e_vif_external_disposition { pending, accepted, rejected, cancelled };

constexpr bool vif_external_command(s_vif_code code,e_vif_unit unit)
{
    if (code.irq || vif_data_vectors(unit) == 0u)
    {
        return false;
    }
    switch (code.command)
    {
    case 0x10u:
    case 0x14u:
    case 0x17u:
        return true;
    case 0x06u:
    case 0x11u:
    case 0x13u:
    case 0x15u:
    case 0x50u:
    case 0x51u:
        return unit == e_vif_unit::vif1;
    default: return false;
    }
}

// A bounded contiguous byte queue across caller-selected transport
// fragments. Capacity is a reference resource limit, not VIF FIFO
// capacity. Caller owns command context and VU memory. A complete
// local command retires atomically; failed and external commands
// remain at the front until an explicit action.
class c_vif_transport
{
public:
    explicit c_vif_transport(e_vif_unit unit,std::size_t max_pending_bytes = 1048580u)
        : m_unit(unit), m_limit(max_pending_bytes)
    {
    }

    c_vif_transport(const c_vif_transport&) = delete;
    c_vif_transport& operator=(const c_vif_transport&) = delete;

    std::span<const std::uint8_t> pending_bytes() const
    {
        return m_bytes;
    }

    std::uint64_t stream_offset() const
    {
        return m_offset;
    }

    bool append(std::span<const std::uint8_t> bytes)
    {
        if (vif_data_vectors(m_unit) == 0u ||
            bytes.size() > m_limit - m_bytes.size() ||
            bytes.size() > ~std::uint64_t{0} - m_offset - m_bytes.size())
        {
            return false;
        }
        // The caller may pass a slice of pending_bytes(); stage before
        // insert so vector reallocation cannot invalidate its input.
        const std::vector<std::uint8_t> copy(bytes.begin(),bytes.end());
        m_bytes.insert(m_bytes.end(),copy.begin(),copy.end());
        return true;
    }

    std::expected<s_vif_transport_frame,e_stream_error> front(
        const s_vif_packet_state& context) const
    {
        const auto entry = read_vif_entry(m_bytes,0u,context.unpack.cycle);
        if (!entry)
        {
            return std::unexpected(entry.error());
        }
        return s_vif_transport_frame{m_offset,entry->code.raw,entry->next_offset};
    }

    std::expected<s_vif_packet_retirement,e_vif_packet_error> retire_local(
        s_vif_packet_state& context,std::span<t_vif_vector> data,
        std::span<t_vif_micro_pair> micro,e_vif_v3_policy v3 = e_vif_v3_policy::reject)
    {
        const auto retired = retire_vif_packet(m_bytes,0u,context,m_unit,data,micro,v3);
        if (!retired)
        {
            return std::unexpected(retired.error());
        }
        consume(retired->next_offset);
        return retired;
    }

    // An external frame is a stream-local receipt, not a DMA or
    // VU-completion token. Only an explicitly accepted, matching
    // non-IRQ external command can remove bytes. Other outcomes
    // preserve the complete pending frame and suffix. The caller
    // must separately publish any externally accepted state effects.
    bool settle_external(const s_vif_transport_frame& frame,
        const s_vif_packet_state& context,e_vif_external_disposition disposition)
    {
        if (disposition != e_vif_external_disposition::accepted &&
            disposition != e_vif_external_disposition::pending &&
            disposition != e_vif_external_disposition::rejected &&
            disposition != e_vif_external_disposition::cancelled)
        {
            return false;
        }
        const auto current = front(context);
        if (!current || current->stream_offset != frame.stream_offset ||
            current->raw != frame.raw || current->bytes != frame.bytes ||
            !vif_external_command(decode_vif(frame.raw),m_unit))
        {
            return false;
        }
        if (disposition == e_vif_external_disposition::accepted)
        {
            consume(frame.bytes);
        }
        return true;
    }

    // Explicit abandonment of the pending bytes; not retirement,
    // device reset or DMA cancellation. Invalidate old receipts.
    void discard_pending()
    {
        consume(m_bytes.size());
    }

private:
    void consume(std::size_t count)
    {
        m_offset += count;
        m_bytes.erase(m_bytes.begin(),m_bytes.begin() +
            static_cast<std::vector<std::uint8_t>::difference_type>(count));
    }

    e_vif_unit m_unit;
    std::size_t m_limit;
    std::uint64_t m_offset{};
    std::vector<std::uint8_t> m_bytes;
};
}
