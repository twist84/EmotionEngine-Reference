#pragma once

#include <ee_reference/devices.hpp>
#include <ee_reference/vu_state.hpp>

#include <expected>
#include <span>

namespace ee_reference
{
// Bounded source-observed packet snapshot, not a live GIF DMA engine.
// Preserve every exact payload word and the caller's transfer identity;
// do not use a fingerprint as a substitute for the packet.
struct s_vu_path1_packet
{
    std::uint64_t identity{};
    unsigned start_qword{}, qwords{}, tags{};
    std::array<s_vu_vector,1024> words{};
};

enum class e_vu_path1_error { invalid_memory, invalid_identity, packet_limit, no_eop, busy };

constexpr std::expected<s_vu_path1_packet,e_vu_path1_error> snapshot_vu_path1(
    std::span<const s_vu_vector> memory, std::uint16_t address, std::uint64_t identity)
{
    using err = e_vu_path1_error;
    if (memory.size() != 1024)
    {
        return std::unexpected(err::invalid_memory);
    }
    if (identity == 0)
    {
        return std::unexpected(err::invalid_identity);
    }
    s_vu_path1_packet packet{};
    packet.identity = identity;
    packet.start_qword = address & 1023u;
    for (; packet.qwords < 1024u;)
    {
        const auto word = memory[(packet.start_qword + packet.qwords) & 1023u];
        const auto tag = devices::decode_gif({std::uint64_t{word[0]} | (std::uint64_t{word[1]} << 32u),
            std::uint64_t{word[2]} | (std::uint64_t{word[3]} << 32u)});
        const auto payload = devices::gif_payload_qwords(tag);
        if (!payload || *payload > 1023u - packet.qwords)
        {
            return std::unexpected(err::packet_limit);
        }
        const unsigned count = *payload + 1u;
        for (unsigned n = 0; n < count; ++n)
        {
            packet.words[packet.qwords+n] = memory[(packet.start_qword+packet.qwords+n)&1023u];
        }
        packet.qwords += count;
        ++packet.tags;
        if (tag.eop)
        {
            return packet;
        }
    }
    return std::unexpected(err::no_eop);
}

struct s_vu_path1_state
{
    std::optional<s_vu_path1_packet> pending{}, published{};
    std::uint64_t last_identity{};
    bool waiting_predecessor{};
};

struct s_vu_path1_inputs
{
    // The caller supplies a strictly increasing transfer identity and
    // whether a preceding PATH1 transfer is active at the eventual T
    // stage. No inferred wait
    // duration, GIF arbitration, or DMA cancellation is performed.
    std::uint64_t identity{};
    bool busy{};
};

constexpr bool request_vu_path1(s_vu_path1_state& state,
    std::span<const s_vu_vector> memory, std::uint16_t address,
    s_vu_path1_inputs input)
{
    if (state.pending || state.waiting_predecessor ||
        (state.published && !input.busy) || input.identity <= state.last_identity)
    {
        return false;
    }
    const auto packet = snapshot_vu_path1(memory,address,input.identity);
    if (!packet)
    {
        return false;
    }
    state.pending = *packet;
    state.last_identity = input.identity;
    // Manual p.52: the second pair issues, including its upper half;
    // the following pair is held until the preceding transfer ends.
    state.waiting_predecessor = input.busy;
    return true;
}

// Only explicit external permission publishes; repeated service calls
// cannot duplicate or overwrite a transfer. Cancellation is restricted
// to matching unobserved pending requests, never a published packet.
constexpr bool publish_vu_path1(s_vu_path1_state& state,
    std::uint64_t identity, bool granted)
{
    if (!granted || !state.pending || state.published ||
        state.pending->identity != identity)
    {
        return false;
    }
    state.published = state.pending;
    state.pending.reset();
    state.waiting_predecessor = false;
    return true;
}

constexpr bool cancel_vu_path1(s_vu_path1_state& state, std::uint64_t identity)
{
    if (!state.pending || state.pending->identity != identity)
    {
        return false;
    }
    state.pending.reset();
    state.waiting_predecessor = false;
    return true;
}

// Caller acknowledges completion/ownership release of the published
// packet. This is not a measured GIF completion event.
constexpr std::optional<s_vu_path1_packet> consume_vu_path1(
    s_vu_path1_state& state, std::uint64_t identity)
{
    if (!state.published || state.published->identity != identity)
    {
        return {};
    }
    auto result = state.published;
    state.published.reset();
    return result;
}
}
