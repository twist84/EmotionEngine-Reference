#pragma once

#include <ee_reference/checkpoint_comparison.hpp>

namespace ee_reference::analysis
{
inline constexpr std::size_t max_oracle_streams = 8u;

struct s_oracle_stream
{
    std::uint32_t source_id, lineage_id;
    std::span<const s_checkpoint_record> records;
};

struct s_oracle_observation
{
    std::optional<std::size_t> index, size, group;
};

struct s_oracle_comparison
{
    s_checkpoint_key key;
    std::array<s_oracle_observation,max_oracle_streams> observations{};
    std::size_t known_count{}, group_count{};
    bool extent_mismatch{}, lineage_conflict{};
};

enum class e_oracle_error { stream_limit, source_identity, record_limit, byte_limit, key_order, empty_payload };

// Caller supplies nonzero source and lineage identifiers and comparable
// checkpoint coordinates. Group labels are the first matching source's
// array index, not votes or correctness rankings. A lineage conflict means
// two sources with the same supplied lineage disagree at this key.
inline std::expected<std::vector<s_oracle_comparison>,e_oracle_error>
compare_oracles(std::span<const s_oracle_stream> streams)
{
    using e = e_oracle_error;
    if (streams.empty() || streams.size() > max_oracle_streams)
    {
        return std::unexpected(e::stream_limit);
    }
    std::size_t records_left = 65536u, bytes_left = 128u * 1024u * 1024u;
    for (std::size_t i = 0; i < streams.size(); ++i)
    {
        const auto& stream = streams[i];
        if (stream.source_id == 0u || stream.lineage_id == 0u)
        {
            return std::unexpected(e::source_identity);
        }
        for (std::size_t j = 0; j < i; ++j)
        {
            if (streams[j].source_id == stream.source_id)
            {
                return std::unexpected(e::source_identity);
            }
        }
        if (stream.records.size() > records_left)
        {
            return std::unexpected(e::record_limit);
        }
        records_left -= stream.records.size();
        for (std::size_t j = 0; j < stream.records.size(); ++j)
        {
            const auto& record = stream.records[j];
            if (j != 0u && !(stream.records[j-1u].key < record.key))
            {
                return std::unexpected(e::key_order);
            }
            if (record.bytes)
            {
                if (record.bytes->empty())
                {
                    return std::unexpected(e::empty_payload);
                }
                if (record.bytes->size() > bytes_left)
                {
                    return std::unexpected(e::byte_limit);
                }
                bytes_left -= record.bytes->size();
            }
        }
    }
    std::vector<s_oracle_comparison> result;
    std::array<std::size_t,max_oracle_streams> cursors{};
    for (;;)
    {
        std::optional<s_checkpoint_key> next;
        for (std::size_t i = 0; i < streams.size(); ++i)
        {
            if (cursors[i] < streams[i].records.size() &&
                (!next || streams[i].records[cursors[i]].key < *next))
            {
                next = streams[i].records[cursors[i]].key;
            }
        }
        if (!next)
        {
            break;
        }
        s_oracle_comparison row{};
        row.key = *next;
        for (std::size_t i = 0; i < streams.size(); ++i)
        {
            if (cursors[i] >= streams[i].records.size() || streams[i].records[cursors[i]].key != *next)
            {
                continue;
            }
            auto& observation = row.observations[i];
            observation.index = cursors[i]++;
            const auto& bytes = streams[i].records[*observation.index].bytes;
            if (!bytes)
            {
                continue;
            }
            ++row.known_count;
            observation.size = bytes->size();
            observation.group = i;
            for (std::size_t j = 0; j < i; ++j)
            {
                const auto& prior = row.observations[j];
                if (!prior.group)
                {
                    continue;
                }
                if (prior.size != observation.size)
                {
                    row.extent_mismatch = true;
                }
                else if (*prior.group == j && *observation.group == i &&
                    std::equal(bytes->begin(),bytes->end(),streams[j].records[*prior.index].bytes->begin()))
                {
                    observation.group = j;
                }
            }
            if (*observation.group == i)
            {
                ++row.group_count;
            }
            for (std::size_t j = 0; j < i; ++j)
            {
                const auto& prior = row.observations[j];
                if (prior.group && prior.group != observation.group && streams[j].lineage_id == streams[i].lineage_id)
                {
                    row.lineage_conflict = true;
                }
            }
        }
        result.push_back(row);
    }
    return result;
}
}
