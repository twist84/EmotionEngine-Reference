#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace ee_reference::devices
{
enum class e_vif_v3_width { bits32, bits16, bits8 };

constexpr unsigned vif_v3_element_bytes(e_vif_v3_width width)
{
    switch (width)
    {
    case e_vif_v3_width::bits32: return 4;
    case e_vif_v3_width::bits16: return 2;
    case e_vif_v3_width::bits8: return 1;
    }
    return 0;
}

enum class e_vif_v3_w_source { zero, following_element };

// The raw iteration and alignment are the peer emitter's internal
// inputs, not a generic packet index or physical address.
constexpr std::optional<e_vif_v3_w_source> observe_peer_v3_w_source(
    e_vif_v3_width width, unsigned iteration, unsigned alignment)
{
    if (alignment > 4 || iteration > 256 || vif_v3_element_bytes(width) == 0)
    {
        return {};
    }
    if (width == e_vif_v3_width::bits16)
    {
        const bool boundary = (iteration % 2u == 0) &&
            ((iteration / 4u + 5u - alignment) % 4u == 0);
        return boundary ? e_vif_v3_w_source::zero : e_vif_v3_w_source::following_element;
    }
    return iteration == alignment ? e_vif_v3_w_source::following_element : e_vif_v3_w_source::zero;
}

enum class e_vif_v3_status { ready, missing_xyz, missing_lookahead, invalid_input };

struct s_vif_v3_observation
{
    e_vif_v3_status status;
    std::array<std::uint32_t, 3> xyz{};
    std::optional<std::uint32_t> runtime_w;
    std::optional<std::uint32_t> peer_w;
    unsigned consumed_bytes;
};

namespace vif_observation_detail
{
constexpr std::uint32_t element(std::span<const std::uint8_t> bytes, unsigned count,
    bool unsigned_value)
{
    std::uint32_t result = 0;
    for (unsigned i = 0; i < count; ++i)
    {
        result |= std::uint32_t{bytes[i]} << (i * 8u);
    }
    if (!unsigned_value && count < 4 && (result & (1u << (count * 8u - 1u))) != 0)
    {
        result |= 0xffffffffu << (count * 8u);
    }
    return result;
}
}

// Input starts at a single source vector; bytes after XYZ are explicit
// caller-supplied lookahead. Never fetch outside the supplied range.
// Both observations refer to data lanes before mask/mode processing.
constexpr s_vif_v3_observation observe_vif_v3(std::span<const std::uint8_t> bytes,
    e_vif_v3_width width, bool unsigned_value, unsigned iteration, unsigned alignment)
{
    s_vif_v3_observation result{e_vif_v3_status::invalid_input, {}, {}, {}, 0};
    const auto source = observe_peer_v3_w_source(width, iteration, alignment);
    const auto count = vif_v3_element_bytes(width);
    if (!source)
    {
        return result;
    }
    if (bytes.size() < count * 3u)
    {
        result.status = e_vif_v3_status::missing_xyz;
        return result;
    }
    for (unsigned lane = 0; lane < 3; ++lane)
    {
        result.xyz[lane] = vif_observation_detail::element(bytes.subspan(lane * count, count),
            count, unsigned_value);
    }
    result.runtime_w = 0;
    result.consumed_bytes = count * 3u;
    if (*source == e_vif_v3_w_source::zero)
    {
        result.peer_w = 0;
    }
    else if (bytes.size() >= count * 4u)
    {
        result.peer_w = vif_observation_detail::element(bytes.subspan(count * 3u, count),
            count, unsigned_value);
    }
    result.status = result.peer_w.has_value() ? e_vif_v3_status::ready :
        e_vif_v3_status::missing_lookahead;
    return result;
}

enum class e_vif_lane_source { data, row, column, protected_lane };

struct s_vif_lane_observation
{
    e_vif_lane_source source;
    std::optional<std::uint32_t> destination;
    std::optional<std::uint32_t> updated_row;
};

// Pinned generic runtime lane projection, including fill and STMOD.
// No claim about VIF FIFO, source cursor or hardware write timing.
constexpr std::optional<s_vif_lane_observation> observe_vif_lane(
    unsigned lane, unsigned cycle, std::uint32_t mask, bool masked, bool fill,
    unsigned mode, bool packed_v4_5, std::uint32_t data,
    const std::array<std::uint32_t, 4>& row, const std::array<std::uint32_t, 4>& column)
{
    if (lane >= 4 || mode >= 4)
    {
        return {};
    }
    const unsigned mask_cycle = cycle < 3 ? cycle : 3;
    auto selection = masked ? (mask >> (mask_cycle * 8u + lane * 2u)) & 3u : 0u;
    if (fill && selection == 0)
    {
        selection = 1;
    }
    switch (selection)
    {
    case 1: return s_vif_lane_observation{e_vif_lane_source::row, row[lane], {}};
    case 2: return s_vif_lane_observation{e_vif_lane_source::column, column[mask_cycle], {}};
    case 3: return s_vif_lane_observation{e_vif_lane_source::protected_lane, {}, {}};
    default:
        if (packed_v4_5)
        {
            mode = 0;
        }
        const auto output = mode == 1 || mode == 2 ? data + row[lane] : data;
        return s_vif_lane_observation{e_vif_lane_source::data, output,
            mode == 2 || mode == 3 ? std::optional<std::uint32_t>{output} : std::nullopt};
    }
}
}
