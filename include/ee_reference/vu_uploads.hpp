#pragma once

#include <ee_reference/device_streams.hpp>

#include <vector>

namespace ee_reference::devices
{
struct s_mpg_word
{
    std::uint32_t lower, upper;
    std::size_t command_offset, payload_offset;
    std::size_t writes;
};

struct s_mpg_image
{
    e_vu_unit unit;
    std::vector<std::optional<s_mpg_word>> slots;
    std::size_t commands = 0;
    std::size_t uploads = 0;
    std::size_t written_pairs = 0;
    std::size_t known_pairs = 0;
    std::size_t overwritten_pairs = 0;
    std::size_t launch_markers = 0;

    const s_mpg_word* at_pc(std::uint32_t pc) const
    {
        if (pc % 8u != 0 || pc / 8u >= slots.size() || !slots[pc / 8u])
        {
            return nullptr;
        }
        return &*slots[pc / 8u];
    }
};

// Non-cryptographic content fingerprint. Include unit, known/unknown
// markers and all known words in slot order; exclude provenance/counters.
// Matching fingerprints alone do not establish equal executable code.
inline std::uint64_t mpg_fingerprint(const s_mpg_image& image)
{
    std::uint64_t value = 14695981039346656037ULL;
    const auto byte = [&](std::uint8_t input)
    {
        value ^= input;
        value *= 1099511628211ULL;
    };
    byte(image.unit == e_vu_unit::vu0 ? 0u : 1u);
    for (const auto& slot : image.slots)
    {
        byte(slot ? 1u : 0u);
        if (slot)
        {
            for (const auto word : {slot->lower, slot->upper})
            {
                for (unsigned i = 0; i < 4; ++i)
                {
                    byte(static_cast<std::uint8_t>(word >> (i * 8u)));
                }
            }
        }
    }
    return value;
}

struct s_mpg_launch
{
    std::size_t command_offset;
    s_vif_code code;
    std::optional<std::uint32_t> candidate_pc;
};

enum class e_mpg_error { framing, command_limit, observer_stopped };

struct s_mpg_error
{
    e_mpg_error code;
    std::size_t offset;
    std::optional<e_stream_error> framing_error;
};

// Reconstruct the final sparse image implied by an explicitly contiguous
// VIF byte stream. This is a static model, not a claim that commands
// executed, that a launch consumed this final image, or that the stream
// came from a legal DMA channel. Unknown initial micro-memory stays unknown.
// The observer receives a borrowed image at each marker, after all
// preceding framed MPG writes and before any subsequent command. It
// must copy data it needs to retain. Returning false stops inspection.
template<typename t_observer>
inline std::expected<s_mpg_image, s_mpg_error> observe_mpg(
    std::span<const std::uint8_t> bytes, e_vu_unit unit, t_observer observer,
    std::optional<s_vif_cycle> cycle = {}, std::size_t max_commands = 1000000)
{
    const unsigned pairs = unit == e_vu_unit::vu0 ? 512u : 2048u;
    s_mpg_image result{unit, std::vector<std::optional<s_mpg_word>>(pairs)};
    for (std::size_t offset = 0; offset < bytes.size();)
    {
        if (result.commands >= max_commands)
        {
            return std::unexpected(s_mpg_error{e_mpg_error::command_limit, offset, {}});
        }
        const auto entry = read_vif_entry(bytes, offset, cycle);
        if (!entry)
        {
            return std::unexpected(s_mpg_error{e_mpg_error::framing, offset, entry.error()});
        }
        ++result.commands;
        const auto code = entry->code;
        if (code.command == 0x4au)
        {
            ++result.uploads;
            const unsigned count = code.num == 0 ? 256u : code.num;
            for (unsigned i = 0; i < count; ++i)
            {
                // MPG immediate is in instruction-pair units. Pinned model
                // wraps at the selected unit's micro-memory size.
                const unsigned index = (code.immediate + i) & (pairs - 1u);
                const auto payload = offset + 4 + std::size_t{i} * 8;
                auto& slot = result.slots[index];
                const auto writes = slot ? slot->writes + 1 : 1;
                if (slot)
                {
                    ++result.overwritten_pairs;
                }
                else
                {
                    ++result.known_pairs;
                }
                slot = s_mpg_word{detail::stream_u32(bytes, payload),
                    detail::stream_u32(bytes, payload + 4), offset, payload, writes};
                ++result.written_pairs;
            }
        }
        else if (code.command == 0x14u || code.command == 0x15u || code.command == 0x17u)
        {
            ++result.launch_markers;
            const s_mpg_launch launch{offset, code, code.command == 0x17u ?
                std::nullopt : std::optional<std::uint32_t>{(code.immediate & (pairs - 1u)) * 8u}};
            if (!observer(launch, static_cast<const s_mpg_image&>(result)))
            {
                return std::unexpected(s_mpg_error{e_mpg_error::observer_stopped, offset, {}});
            }
        }
        cycle = entry->next_cycle;
        offset = entry->next_offset;
    }
    return result;
}

inline std::expected<s_mpg_image, s_mpg_error> reconstruct_mpg(
    std::span<const std::uint8_t> bytes, e_vu_unit unit,
    std::optional<s_vif_cycle> cycle = {}, std::size_t max_commands = 1000000)
{
    return observe_mpg(bytes, unit, [](const s_mpg_launch&, const s_mpg_image&) { return true; },
                       cycle, max_commands);
}
}
