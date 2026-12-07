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
    streams[1].source_id = 1u;
    if (a::compare_oracles(streams).error() != e::source_identity || a::compare_oracles({}).error() != e::stream_limit)
    {
        return 6;
    }
    return 0;
}
