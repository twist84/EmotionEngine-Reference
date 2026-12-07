#include <ee_reference/multi_oracle.hpp>

namespace a = ee_reference::analysis;
using e = a::e_oracle_error;

int main()
{
    constexpr std::array<std::uint8_t,2> x{1u,2u}, y{1u,3u};
    constexpr a::s_checkpoint_key key{7u,2u,3u};
    // Missing, explicit unknown, two equal-length alternatives, shorter value.
    for (unsigned mask = 0; mask < 625u; ++mask)
    {
        std::array<a::s_checkpoint_record,4> records{};
        std::array<a::s_oracle_stream,4> streams{};
        std::array<unsigned,4> states{};
        unsigned value = mask;
        for (std::size_t i = 0; i < streams.size(); ++i)
        {
            states[i] = value % 5u;
            value /= 5u;
            records[i].key = key;
            if (states[i] >= 2u)
            {
                records[i].bytes = states[i] == 2u ? std::span<const std::uint8_t>(x) :
                    states[i] == 3u ? std::span<const std::uint8_t>(y) : std::span<const std::uint8_t>(x).first(1u);
            }
            streams[i] = {static_cast<std::uint32_t>(i+1u),static_cast<std::uint32_t>(i/2u+1u),
                std::span(records).subspan(i,states[i] == 0u ? 0u : 1u)};
        }
        const auto result = a::compare_oracles(streams);
        if (!result || result->size() != (mask == 0u ? 0u : 1u))
        {
            return 1;
        }
        if (mask == 0u)
        {
            continue;
        }
        const auto& row = result->front();
        std::size_t known = 0, groups = 0;
        bool extent = false, conflict = false;
        for (std::size_t i = 0; i < states.size(); ++i)
        {
            const auto& item = row.observations[i];
            if (item.index.has_value() != (states[i] != 0u) || item.group.has_value() != (states[i] >= 2u) ||
                item.size.has_value() != (states[i] >= 2u))
            {
                return 2;
            }
            if (states[i] < 2u)
            {
                continue;
            }
            ++known;
            std::size_t group = i;
            for (std::size_t j = 0; j < i; ++j)
            {
                if (states[j] >= 2u)
                {
                    if (states[j] == states[i] && group == i)
                    {
                        group = j;
                    }
                    extent = extent || ((states[j] == 4u) != (states[i] == 4u));
                    conflict = conflict || (j/2u == i/2u && states[j] != states[i]);
                }
            }
            groups += group == i ? 1u : 0u;
            if (item.group != group || item.index != 0u || item.size != (states[i] == 4u ? 1u : 2u))
            {
                return 3;
            }
        }
        if (row.key != key || row.known_count != known || row.group_count != groups ||
            row.extent_mismatch != extent || row.lineage_conflict != conflict)
        {
            return 4;
        }
    }
    const std::array<a::s_checkpoint_record,2> records{{{key,std::span(x)},{{9u,2u,3u},std::span(y)}}};
    std::array<a::s_oracle_stream,2> streams{{{1u,1u,records},{2u,1u,std::span(records).last(1u)}}};
    const auto union_result = a::compare_oracles(streams);
    if (!union_result || union_result->size() != 2u || (*union_result)[0].known_count != 1u ||
        (*union_result)[1].known_count != 2u || (*union_result)[1].group_count != 1u)
    {
        return 5;
    }
    const auto rejects = [](auto input, e expected)
    {
        const auto result = a::compare_oracles(input);
        return !result && result.error() == expected;
    };
    streams[1].source_id = 1u;
    if (!rejects(streams,e::source_identity) ||
        !rejects(std::span<const a::s_oracle_stream>{},e::stream_limit))
    {
        return 6;
    }
    streams[1].source_id = 0u;
    if (!rejects(streams,e::source_identity))
    {
        return 7;
    }
    streams[1].source_id = 2u;
    streams[1].lineage_id = 0u;
    if (!rejects(streams,e::source_identity))
    {
        return 8;
    }
    std::array<a::s_oracle_stream,9> limits{};
    for (std::size_t i = 0; i < limits.size(); ++i)
    {
        limits[i] = {static_cast<std::uint32_t>(i+1u),1u,records};
    }
    const auto maximum = a::compare_oracles(std::span(limits).first(8u));
    if (!maximum || maximum->size() != 2u || maximum->front().known_count != 8u ||
        maximum->front().group_count != 1u || maximum->front().observations[7].group != 0u ||
        !rejects(limits,e::stream_limit))
    {
        return 9;
    }
    auto malformed = records;
    malformed[1].key = malformed[0].key;
    streams[0].records = malformed;
    streams[1].lineage_id = 1u;
    if (!rejects(streams,e::key_order))
    {
        return 10;
    }
    malformed = records;
    std::swap(malformed[0],malformed[1]);
    if (!rejects(streams,e::key_order))
    {
        return 11;
    }
    malformed = records;
    malformed[0].bytes = std::span<const std::uint8_t>{};
    if (!rejects(streams,e::empty_payload))
    {
        return 12;
    }
    std::vector<a::s_checkpoint_record> large(65537u);
    for (std::size_t i = 0; i < large.size(); ++i)
    {
        large[i].key = {i,0u,0u};
    }
    streams[0].records = std::span(large).first(32768u);
    streams[1].records = std::span(large).subspan(32768u,32768u);
    const auto full = a::compare_oracles(streams);
    if (!full || full->size() != 65536u || full->front().known_count != 0u ||
        full->back().key.ordinal != 65535u)
    {
        return 13;
    }
    streams[1].records = std::span(large).subspan(32768u);
    if (!rejects(streams,e::record_limit))
    {
        return 14;
    }
    const std::vector<std::uint8_t> payload(16u*1024u*1024u);
    std::array<a::s_checkpoint_record,9> extents{};
    for (std::size_t i = 0; i < extents.size(); ++i)
    {
        extents[i] = {{i,0u,0u},std::span(payload)};
    }
    extents.back().bytes = std::span(payload).first(1u);
    streams[0].records = std::span(extents).first(4u);
    streams[1].records = std::span(extents).subspan(4u,4u);
    const auto byte_boundary = a::compare_oracles(streams);
    if (!byte_boundary || byte_boundary->size() != 8u ||
        byte_boundary->front().observations[0].size != payload.size())
    {
        return 15;
    }
    streams[1].records = std::span(extents).subspan(4u);
    if (!rejects(streams,e::byte_limit))
    {
        return 16;
    }
    return 0;
}
