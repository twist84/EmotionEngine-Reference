#pragma once

#include <ee_reference/device_streams.hpp>
#include <ee_reference/sif_observations.hpp>

#include <vector>

namespace ee_reference::devices
{
enum class e_sif_rpc_kind { bind, call, other_data, end };
enum class e_sif_rpc_error { truncated, invalid_size, unsupported };

struct s_sif_rpc_record
{
    s_sif_header header;
    e_sif_rpc_kind kind;
    std::uint32_t record_id, packet_address, rpc_id;
    std::uint32_t client;
    // Retain all remaining body words, including unused trailing
    // words. Guest addresses and signed fields are opaque raw bits.
    std::array<std::uint32_t,8> tail{};
};

// Explicit 32-bit guest wire record, not a host struct cast. The
// pinned SDK uses 64-byte RPC packets; no arbitrary short-layout
// or DMA padding interpretation is inferred here.
constexpr std::expected<s_sif_rpc_record,e_sif_rpc_error> read_sif_rpc(
    std::span<const std::uint8_t> bytes)
{
    if (bytes.size() < 16u)
    {
        return std::unexpected(e_sif_rpc_error::truncated);
    }
    const auto header = decode_sif_header({detail::stream_u32(bytes,0u),
        detail::stream_u32(bytes,4u),detail::stream_u32(bytes,8u),
        detail::stream_u32(bytes,12u)});
    if (header.psize != 64u)
    {
        return std::unexpected(e_sif_rpc_error::invalid_size);
    }
    if (bytes.size() < header.psize)
    {
        return std::unexpected(e_sif_rpc_error::truncated);
    }
    if (bytes.size() != header.psize)
    {
        return std::unexpected(e_sif_rpc_error::invalid_size);
    }
    e_sif_rpc_kind kind{};
    switch (header.cid)
    {
    case 0x80000009u: kind = e_sif_rpc_kind::bind; break;
    case 0x8000000au: kind = e_sif_rpc_kind::call; break;
    case 0x8000000cu: kind = e_sif_rpc_kind::other_data; break;
    case 0x80000008u: kind = e_sif_rpc_kind::end; break;
    default: return std::unexpected(e_sif_rpc_error::unsupported);
    }
    s_sif_rpc_record result{header,kind,detail::stream_u32(bytes,16u),
        detail::stream_u32(bytes,20u),detail::stream_u32(bytes,24u),
        detail::stream_u32(bytes,28u),{}};
    for (unsigned i = 0u; i < result.tail.size(); ++i)
    {
        result.tail[i] = detail::stream_u32(bytes,32u+i*4u);
    }
    return result;
}

constexpr bool valid_sif_rpc_kind(const s_sif_rpc_record& record)
{
    return record.header.psize == 64u &&
        ((record.kind == e_sif_rpc_kind::bind && record.header.cid == 0x80000009u) ||
        (record.kind == e_sif_rpc_kind::call && record.header.cid == 0x8000000au) ||
        (record.kind == e_sif_rpc_kind::other_data && record.header.cid == 0x8000000cu) ||
        (record.kind == e_sif_rpc_kind::end && record.header.cid == 0x80000008u));
}

struct s_sif_rpc_call_fields
{
    std::uint32_t number, send_size, receive_buffer, receive_size, response_mode, server;
};

constexpr std::optional<s_sif_rpc_call_fields> sif_rpc_call_fields(const s_sif_rpc_record& record)
{
    if (!valid_sif_rpc_kind(record) || record.kind != e_sif_rpc_kind::call)
    {
        return {};
    }
    return s_sif_rpc_call_fields{record.tail[0],record.tail[1],record.tail[2],
        record.tail[3],record.tail[4],record.tail[5]};
}

struct s_sif_rpc_end_fields
{
    std::uint32_t request_cid, server, buffer, callback_buffer;
};

constexpr std::optional<s_sif_rpc_end_fields> sif_rpc_end_fields(const s_sif_rpc_record& record)
{
    if (!valid_sif_rpc_kind(record) || record.kind != e_sif_rpc_kind::end)
    {
        return {};
    }
    return s_sif_rpc_end_fields{record.tail[0],record.tail[1],record.tail[2],record.tail[3]};
}

// Candidate matching is conservative and read-only. SDK end handlers
// correlate by client and original CID; bind/rdata copy packet address,
// but call-end does not universally echo it or the request RPC ID.
// Never treat a raw reply ID as a reliable lifetime token.
struct s_sif_rpc_request_view
{
    e_sif_side sender;
    s_sif_rpc_record request;
    std::uint64_t observation_id;
};

struct s_sif_rpc_candidate
{
    std::size_t index;
    std::uint64_t observation_id;
    bool packet_address_equal, rpc_id_equal, record_id_equal;
};

inline std::optional<std::vector<s_sif_rpc_candidate>> correlate_sif_rpc_end(
    e_sif_side reply_sender,const s_sif_rpc_record& reply,
    std::span<const s_sif_rpc_request_view> requests,std::size_t max_requests = 4096u)
{
    const auto fields = sif_rpc_end_fields(reply);
    if (!fields || reply.client == 0u || requests.size() > max_requests ||
        (reply_sender != e_sif_side::ee && reply_sender != e_sif_side::iop) ||
        (fields->request_cid != 0x80000009u && fields->request_cid != 0x8000000au &&
            fields->request_cid != 0x8000000cu))
    {
        return {};
    }
    std::vector<s_sif_rpc_candidate> matches;
    for (std::size_t i = 0u; i < requests.size(); ++i)
    {
        const auto& request = requests[i];
        if (!valid_sif_rpc_kind(request.request) || request.request.kind == e_sif_rpc_kind::end ||
            (request.sender != e_sif_side::ee && request.sender != e_sif_side::iop))
        {
            return {};
        }
        if (request.sender != reply_sender && request.request.client == reply.client &&
            request.request.header.cid == fields->request_cid)
        {
            matches.push_back({i,request.observation_id,
                request.request.packet_address == reply.packet_address,
                request.request.rpc_id == reply.rpc_id,
                request.request.record_id == reply.record_id});
        }
    }
    return matches;
}
}
