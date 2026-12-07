#pragma once

#include <algorithm>
#include <array>
#include <compare>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <vector>

namespace ee_reference::analysis
{
// Caller establishes equal capture configuration, boundary and field
// encoding. Ordinals are not wall-clock time or guest cycle counts.
struct s_checkpoint_key
{
    std::uint64_t ordinal;
    std::uint32_t domain, field;
    constexpr auto operator<=>(const s_checkpoint_key&) const = default;
};

struct s_checkpoint_record
{
    s_checkpoint_key key;
    std::optional<std::span<const std::uint8_t>> bytes; // null: observed unknown
};

enum class e_checkpoint_relation
{
    incomplete, extent_mismatch, all_equal, candidate_matches_reference,
    baseline_matches_reference, shared_difference, distinct_differences
};

struct s_checkpoint_byte_difference
{
    std::size_t count{};
    std::optional<std::size_t> first;
};

struct s_checkpoint_comparison
{
    s_checkpoint_key key;
    // Order: reference, baseline, candidate. Missing index and explicit
    // unknown payload are different observations; do not impute zeros.
    std::array<std::optional<std::size_t>,3> indices{};
    std::array<bool,3> known{};
    std::array<std::optional<std::size_t>,3> sizes{};
    e_checkpoint_relation relation{e_checkpoint_relation::incomplete};
    // Pair order: reference/baseline, reference/candidate, baseline/candidate.
    std::array<std::optional<s_checkpoint_byte_difference>,3> differences{};
};

enum class e_checkpoint_error { record_limit, byte_limit, key_order, empty_payload };

inline std::optional<s_checkpoint_byte_difference> compare_checkpoint_bytes(
    std::span<const std::uint8_t> a,std::span<const std::uint8_t> b)
{
    if (a.size()!=b.size())
    {
        return {};
    }
    s_checkpoint_byte_difference result{};
    for (std::size_t i=0u;i<a.size();++i)
    {
        if (a[i]!=b[i])
        {
            ++result.count;
            if (!result.first)
            {
                result.first=i;
            }
        }
    }
    return result;
}

// Exact sorted-key union. No fuzzy alignment, fingerprint substitution,
// numerical tolerance, or assumed hardware provenance. Reference can
// be any explicitly identified oracle. Missing or unequal-sized records
// never become matches. Bounds apply to aggregate input and output.
inline std::expected<std::vector<s_checkpoint_comparison>,e_checkpoint_error>
compare_checkpoints(std::span<const s_checkpoint_record> reference,
    std::span<const s_checkpoint_record> baseline,
    std::span<const s_checkpoint_record> candidate)
{
    using e=e_checkpoint_error;
    using k=e_checkpoint_relation;
    constexpr std::size_t max_records=65536u, max_bytes=128u*1024u*1024u;
    const std::array streams{reference,baseline,candidate};
    std::size_t records_left=max_records, bytes_left=max_bytes;
    for (const auto stream : streams)
    {
        if (stream.size()>records_left)
        {
            return std::unexpected(e::record_limit);
        }
        records_left-=stream.size();
        for (std::size_t i=0u;i<stream.size();++i)
        {
            if (i!=0u && !(stream[i-1u].key<stream[i].key))
            {
                return std::unexpected(e::key_order);
            }
            if (stream[i].bytes)
            {
                if (stream[i].bytes->empty())
                {
                    return std::unexpected(e::empty_payload);
                }
                if (stream[i].bytes->size()>bytes_left)
                {
                    return std::unexpected(e::byte_limit);
                }
                bytes_left-=stream[i].bytes->size();
            }
        }
    }
    std::array<std::size_t,3> cursors{};
    std::vector<s_checkpoint_comparison> result;
    result.reserve(max_records-records_left);
    for (;;)
    {
        std::optional<s_checkpoint_key> next;
        for (std::size_t i=0u;i<streams.size();++i)
        {
            if (cursors[i]<streams[i].size() &&
                (!next || streams[i][cursors[i]].key<*next))
            {
                next=streams[i][cursors[i]].key;
            }
        }
        if (!next)
        {
            break;
        }
        s_checkpoint_comparison row{};
        row.key=*next;
        std::array<std::span<const std::uint8_t>,3> payloads{};
        for (std::size_t i=0u;i<streams.size();++i)
        {
            if (cursors[i]<streams[i].size() && streams[i][cursors[i]].key==*next)
            {
                row.indices[i]=cursors[i];
                const auto& record=streams[i][cursors[i]++];
                if (record.bytes)
                {
                    row.known[i]=true;
                    row.sizes[i]=record.bytes->size();
                    payloads[i]=*record.bytes;
                }
            }
        }
        constexpr std::array pairs{
            std::array<std::size_t,2>{0u,1u},
            std::array<std::size_t,2>{0u,2u},
            std::array<std::size_t,2>{1u,2u}};
        for (std::size_t i=0u;i<pairs.size();++i)
        {
            const auto x=pairs[i][0], y=pairs[i][1];
            if (row.known[x] && row.known[y] && row.sizes[x]==row.sizes[y])
            {
                row.differences[i]=compare_checkpoint_bytes(payloads[x],payloads[y]);
            }
        }
        if (row.known[0] && row.known[1] && row.known[2])
        {
            if (!row.differences[0] || !row.differences[1] || !row.differences[2])
            {
                row.relation=k::extent_mismatch;
            }
            else
            {
                const bool rb=row.differences[0]->count==0u;
                const bool rc=row.differences[1]->count==0u;
                const bool bc=row.differences[2]->count==0u;
                row.relation=rb && rc?k::all_equal:rc?k::candidate_matches_reference:
                    rb?k::baseline_matches_reference:bc?k::shared_difference:k::distinct_differences;
            }
        }
        result.push_back(row);
    }
    return result;
}
}
