#pragma once

#include <ee_reference/gs_address.hpp>

#include <span>
#include <utility>
#include <vector>

namespace ee_reference::devices
{
inline constexpr std::size_t gs_vram_bytes = 4u * 1024u * 1024u;

// Logical little-endian payload bits, not a colour conversion. The
// location already includes the storage-format shift and VRAM wrap.
constexpr bool valid_gs_payload_location(s_gs_pixel_location location)
{
    return location.byte_offset < gs_vram_bytes &&
        (location.payload_bits == 4u || location.payload_bits == 8u ||
            location.payload_bits == 16u || location.payload_bits == 24u ||
            location.payload_bits == 32u) &&
        (location.payload_bits == 4u ? location.bit_offset == 0u ||
            location.bit_offset == 4u : location.bit_offset == 0u) &&
        (location.bit_offset + location.payload_bits + 7u) / 8u <=
            gs_vram_bytes - location.byte_offset;
}

namespace gs_transfer_detail
{
constexpr std::uint32_t read_bits(std::span<const std::uint8_t> bytes,
    std::uint64_t first, unsigned count)
{
    std::uint32_t value = 0;
    for (unsigned i = 0; i < count; ++i)
    {
        const auto bit = first + i;
        value |= std::uint32_t{(bytes[static_cast<std::size_t>(bit / 8u)] >>
            (bit % 8u)) & 1u} << i;
    }
    return value;
}

constexpr void write_bits(std::span<std::uint8_t> bytes,
    std::uint64_t first, unsigned count, std::uint32_t value)
{
    for (unsigned i = 0; i < count; ++i)
    {
        const auto bit = first + i;
        auto& byte = bytes[static_cast<std::size_t>(bit / 8u)];
        const unsigned mask = 1u << (bit % 8u);
        byte = static_cast<std::uint8_t>((byte & ~mask) |
            (((value >> i) & 1u) != 0 ? mask : 0u));
    }
}

constexpr std::uint64_t first_bit(s_gs_pixel_location location)
{
    return std::uint64_t{location.byte_offset} * 8u + location.bit_offset;
}

// Refuse zero stride and fractional page strides for execution.
// The separate address query retains these raw field observations.
constexpr bool supported_buffer(const s_gs_transfer_buffer& buffer)
{
    const auto geometry = gs_pixel_geometry(buffer.psm);
    return geometry && buffer.base_block < 16384u && buffer.width_raw > 0u &&
        buffer.width_raw < 64u &&
        (buffer.width_raw * 64u) % geometry->page_width == 0u;
}

constexpr bool intersects(std::span<const std::uint8_t> marks,
    s_gs_pixel_location location)
{
    const auto first = first_bit(location);
    for (unsigned i = 0; i < location.payload_bits; ++i)
    {
        const auto bit = first + i;
        if ((marks[static_cast<std::size_t>(bit / 8u)] & (1u << (bit % 8u))) != 0)
        {
            return true;
        }
    }
    return false;
}

constexpr void mark(std::span<std::uint8_t> marks,s_gs_pixel_location location)
{
    write_bits(marks,first_bit(location),location.payload_bits,0xffffffffu);
}
}

constexpr std::optional<std::uint32_t> read_gs_payload(
    std::span<const std::uint8_t> vram,s_gs_pixel_location location)
{
    if (vram.size() != gs_vram_bytes || !valid_gs_payload_location(location))
    {
        return {};
    }
    return gs_transfer_detail::read_bits(vram,gs_transfer_detail::first_bit(location),
        location.payload_bits);
}

constexpr bool write_gs_payload(std::span<std::uint8_t> vram,
    s_gs_pixel_location location,std::uint32_t value)
{
    if (vram.size() != gs_vram_bytes || !valid_gs_payload_location(location))
    {
        return false;
    }
    gs_transfer_detail::write_bits(vram,gs_transfer_detail::first_bit(location),
        location.payload_bits,value);
    return true;
}

struct s_gs_copy_pixel
{
    s_gs_pixel_location source, destination;
};

struct s_gs_copy_plan
{
    std::vector<s_gs_copy_pixel> pixels;
    bool overlap{}, read_after_write{}, repeated_destination{};
};

// Classify physical payload-bit intersections, not coordinate
// rectangle intersections. Normalized aliases, depth XOR and
// high/low nibble sharing are covered by the same bit-level query.
// Equal payload widths only; no colour conversion inferred.
inline std::optional<s_gs_copy_plan> plan_gs_local_copy(
    const s_gs_transfer_descriptor& transfer,std::size_t max_pixels = 65536u)
{
    const auto count = std::uint64_t{transfer.width} * transfer.height;
    if (!observe_gs_copy_coordinates(transfer,0) || count > max_pixels ||
        !gs_transfer_detail::supported_buffer(transfer.source) ||
        !gs_transfer_detail::supported_buffer(transfer.destination))
    {
        return {};
    }
    const auto source = gs_pixel_geometry(transfer.source.psm);
    const auto destination = gs_pixel_geometry(transfer.destination.psm);
    if (source->payload_bits != destination->payload_bits)
    {
        return {};
    }
    s_gs_copy_plan plan{};
    plan.pixels.reserve(static_cast<std::size_t>(count));
    std::vector<std::uint8_t> reads(gs_vram_bytes), writes(gs_vram_bytes);
    for (std::uint64_t i = 0; i < count; ++i)
    {
        const auto coords = *observe_gs_copy_coordinates(transfer,i);
        const auto src = observe_gs_surface_pixel(transfer.source,coords.source_x,coords.source_y);
        const auto dst = observe_gs_surface_pixel(transfer.destination,
            coords.destination_x,coords.destination_y);
        if (!src || !dst || !valid_gs_payload_location(src->wrapped) ||
            !valid_gs_payload_location(dst->wrapped))
        {
            return {};
        }
        plan.read_after_write |= gs_transfer_detail::intersects(writes,src->wrapped);
        plan.repeated_destination |= gs_transfer_detail::intersects(writes,dst->wrapped);
        gs_transfer_detail::mark(reads,src->wrapped);
        plan.overlap |= gs_transfer_detail::intersects(reads,dst->wrapped);
        gs_transfer_detail::mark(writes,dst->wrapped);
        plan.pixels.push_back({src->wrapped,dst->wrapped});
    }
    plan.overlap |= plan.read_after_write;
    return plan;
}

// Two explicit overlap candidates, not a hardware verdict. Repeated
// destination bits are rejected for every policy. The default rejects
// even harmless overlap rather than silently choose buffering.
enum class e_gs_copy_policy { reject_overlap, nominal_order, source_snapshot };

inline bool execute_gs_local_copy(std::span<std::uint8_t> vram,
    const s_gs_transfer_descriptor& transfer,
    e_gs_copy_policy policy = e_gs_copy_policy::reject_overlap,
    std::size_t max_pixels = 65536u)
{
    if (vram.size() != gs_vram_bytes ||
        (policy != e_gs_copy_policy::reject_overlap &&
            policy != e_gs_copy_policy::nominal_order &&
            policy != e_gs_copy_policy::source_snapshot))
    {
        return false;
    }
    const auto plan = plan_gs_local_copy(transfer,max_pixels);
    if (!plan || plan->repeated_destination ||
        (plan->overlap && policy == e_gs_copy_policy::reject_overlap))
    {
        return false;
    }
    std::vector<std::uint32_t> snapshot;
    if (policy == e_gs_copy_policy::source_snapshot)
    {
        snapshot.reserve(plan->pixels.size());
        for (const auto& pixel : plan->pixels)
        {
            snapshot.push_back(*read_gs_payload(vram,pixel.source));
        }
    }
    for (std::size_t i = 0; i < plan->pixels.size(); ++i)
    {
        const auto& pixel = plan->pixels[i];
        const auto value = policy == e_gs_copy_policy::source_snapshot ?
            snapshot[i] : *read_gs_payload(vram,pixel.source);
        write_gs_payload(vram,pixel.destination,value);
    }
    return true;
}

// Logical host transfers use increasing X then Y, independent of
// local-copy DIRX/DIRY. Only active-side buffer fields matter.
// This is a bounded normalized payload model, not a bus protocol.
struct s_gs_host_plan
{
    s_gs_transfer_extent extent;
    std::vector<s_gs_pixel_location> pixels;
};

inline std::optional<s_gs_host_plan> plan_gs_host_transfer(
    const s_gs_transfer_descriptor& transfer,std::size_t max_pixels = 65536u)
{
    const auto extent = gs_host_transfer_extent(transfer);
    const bool upload = transfer.direction == 0u;
    const auto& buffer = upload ? transfer.destination : transfer.source;
    const auto x = upload ? transfer.destination_x : transfer.source_x;
    const auto y = upload ? transfer.destination_y : transfer.source_y;
    if (!extent || extent->pixels > max_pixels || transfer.order >= 4u ||
        x >= 2048u || y >= 2048u || !gs_transfer_detail::supported_buffer(buffer))
    {
        return {};
    }
    s_gs_host_plan plan{*extent,{}};
    plan.pixels.reserve(static_cast<std::size_t>(extent->pixels));
    std::vector<std::uint8_t> writes(upload ? gs_vram_bytes : 0u);
    for (std::uint64_t i = 0; i < extent->pixels; ++i)
    {
        const auto px = (x + static_cast<unsigned>(i % transfer.width)) % 2048u;
        const auto py = (y + static_cast<unsigned>(i / transfer.width)) % 2048u;
        const auto location = observe_gs_surface_pixel(buffer,px,py);
        if (!location || !valid_gs_payload_location(location->wrapped))
        {
            return {};
        }
        if (upload)
        {
            if (gs_transfer_detail::intersects(writes,location->wrapped))
            {
                return {};
            }
            gs_transfer_detail::mark(writes,location->wrapped);
        }
        plan.pixels.push_back(location->wrapped);
    }
    return plan;
}

namespace gs_transfer_detail
{
inline std::vector<std::uint8_t> pack_host_payload(
    std::span<const std::uint8_t> vram,const s_gs_host_plan& plan)
{
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(plan.extent.rounded_bytes));
    std::uint64_t cursor = 0;
    for (const auto location : plan.pixels)
    {
        const auto value = *read_gs_payload(vram,location);
        write_bits(bytes,cursor,location.payload_bits,value);
        cursor += location.payload_bits;
    }
    return bytes;
}

inline void unpack_host_payload(std::span<std::uint8_t> vram,
    const s_gs_host_plan& plan,std::span<const std::uint8_t> bytes)
{
    std::uint64_t cursor = 0;
    for (const auto location : plan.pixels)
    {
        const auto value = read_bits(bytes,cursor,location.payload_bits);
        write_gs_payload(vram,location,value);
        cursor += location.payload_bits;
    }
}
}

// Explicit logical byte stream. Upload commits only when all logical
// bytes arrive; download snapshots at begin. Excess packet padding,
// bus/FIFO publication, mid-transfer register writes and hardware
// cancellation effects are deliberately not inferred. The caller
// supplies the intended VRAM at upload completion.
class c_gs_host_transfer
{
public:
    c_gs_host_transfer() = default;
    c_gs_host_transfer(const c_gs_host_transfer&) = delete;
    c_gs_host_transfer& operator=(const c_gs_host_transfer&) = delete;

    // Moving a staged transfer hands off its logical payload and
    // resets the source to idle, rather than leave an active empty plan.
    c_gs_host_transfer(c_gs_host_transfer&& other) noexcept
    {
        *this = std::move(other);
    }

    c_gs_host_transfer& operator=(c_gs_host_transfer&& other) noexcept
    {
        if (this != &other)
        {
            m_plan = std::move(other.m_plan);
            m_bytes = std::move(other.m_bytes);
            m_read_offset = other.m_read_offset;
            m_direction = other.m_direction;
            other.cancel();
        }
        return *this;
    }

    unsigned direction() const
    {
        return m_direction;
    }

    std::size_t remaining_bytes() const
    {
        if (m_direction == 0u)
        {
            return static_cast<std::size_t>(m_plan.extent.rounded_bytes) - m_bytes.size();
        }
        if (m_direction == 1u)
        {
            return m_bytes.size() - m_read_offset;
        }
        return 0u;
    }

    bool begin(const s_gs_transfer_descriptor& transfer,
        std::span<const std::uint8_t> vram,std::size_t max_pixels = 65536u)
    {
        if (m_direction != 3u || vram.size() != gs_vram_bytes)
        {
            return false;
        }
        auto plan = plan_gs_host_transfer(transfer,max_pixels);
        if (!plan)
        {
            return false;
        }
        std::vector<std::uint8_t> bytes;
        if (transfer.direction == 1u)
        {
            bytes = gs_transfer_detail::pack_host_payload(vram,*plan);
        }
        else
        {
            bytes.reserve(static_cast<std::size_t>(plan->extent.rounded_bytes));
        }
        m_plan = std::move(*plan);
        m_bytes = std::move(bytes);
        m_read_offset = 0u;
        m_direction = transfer.direction;
        return true;
    }

    bool push(std::span<std::uint8_t> vram,std::span<const std::uint8_t> bytes)
    {
        if (m_direction != 0u || vram.size() != gs_vram_bytes ||
            bytes.empty() || bytes.size() > remaining_bytes())
        {
            return false;
        }
        m_bytes.insert(m_bytes.end(),bytes.begin(),bytes.end());
        if (remaining_bytes() == 0u)
        {
            gs_transfer_detail::unpack_host_payload(vram,m_plan,m_bytes);
            cancel();
        }
        return true;
    }

    std::optional<std::vector<std::uint8_t>> pull(std::size_t count)
    {
        if (m_direction != 1u || count == 0u || count > remaining_bytes())
        {
            return {};
        }
        const auto chunk = std::span<const std::uint8_t>(m_bytes).subspan(m_read_offset,count);
        std::vector<std::uint8_t> result(chunk.begin(),chunk.end());
        m_read_offset += count;
        if (remaining_bytes() == 0u)
        {
            cancel();
        }
        return result;
    }

    void cancel()
    {
        m_direction = 3u;
        m_plan = {};
        m_bytes.clear();
        m_read_offset = 0u;
    }

private:
    unsigned m_direction{3u};
    s_gs_host_plan m_plan{};
    std::vector<std::uint8_t> m_bytes;
    std::size_t m_read_offset{};
};
}
