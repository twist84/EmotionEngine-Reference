// Test-only transport for the existing native multi-oracle API.
#include <ee_reference/multi_oracle.hpp>

#include <charconv>
#include <iostream>
#include <sstream>
#include <string>

namespace a = ee_reference::analysis;

struct s_owned_record
{
    a::s_checkpoint_key key{};
    std::optional<std::vector<std::uint8_t>> bytes;
};

bool parse_bytes(const std::string& token,std::vector<std::uint8_t>& bytes)
{
    if (token.empty() || token.size() % 2u != 0u || token.size() > 256u)
    {
        return false;
    }
    for (std::size_t i = 0u; i < token.size(); i += 2u)
    {
        unsigned value{};
        const auto first = token.data()+i;
        const auto parsed = std::from_chars(first,first+2u,value,16);
        if (parsed.ec != std::errc{} || parsed.ptr != first+2u || value > 255u)
        {
            return false;
        }
        bytes.push_back(static_cast<std::uint8_t>(value));
    }
    return true;
}

int main()
{
    std::size_t count{};
    if (!(std::cin >> count) || count == 0u || count > a::max_oracle_streams)
    {
        return 1;
    }
    std::array<a::s_oracle_stream,a::max_oracle_streams> streams{};
    std::array<std::vector<s_owned_record>,a::max_oracle_streams> owned;
    std::array<std::vector<a::s_checkpoint_record>,a::max_oracle_streams> views;
    for (std::size_t i = 0u; i < count; ++i)
    {
        if (!(std::cin >> streams[i].source_id >> streams[i].lineage_id))
        {
            return 2;
        }
    }
    std::string line, extra;
    std::getline(std::cin,line);
    if (std::istringstream(line) >> extra)
    {
        return 3;
    }
    std::optional<a::s_checkpoint_key> previous;
    std::size_t total{};
    for (; std::getline(std::cin,line);)
    {
        a::s_checkpoint_key key{};
        std::istringstream row(line);
        if (line.size() > 4096u || !(row >> key.ordinal >> key.domain >> key.field) ||
            (previous && !(*previous < key)))
        {
            return 3;
        }
        previous = key;
        bool present = false;
        for (std::size_t i = 0u; i < count; ++i)
        {
            std::string value;
            if (!(row >> value))
            {
                return 3;
            }
            if (value == "-")
            {
                continue;
            }
            present = true;
            if (++total > 65536u)
            {
                return 4;
            }
            s_owned_record record{key,{}};
            if (value != "?")
            {
                record.bytes.emplace();
                if (!parse_bytes(value,*record.bytes))
                {
                    return 3;
                }
            }
            owned[i].push_back(std::move(record));
        }
        if (!present || (row >> extra))
        {
            return 3;
        }
    }
    if (!std::cin.eof() || !previous)
    {
        return 3;
    }
    for (std::size_t i = 0u; i < count; ++i)
    {
        for (const auto& record : owned[i])
        {
            a::s_checkpoint_record view{record.key,{}};
            if (record.bytes)
            {
                view.bytes = std::span(*record.bytes);
            }
            views[i].push_back(view);
        }
        streams[i].records = views[i];
    }
    const auto result = a::compare_oracles(std::span(streams).first(count));
    if (!result)
    {
        return 5;
    }
    for (const auto& row : *result)
    {
        std::cout << row.key.ordinal << ' ' << row.key.domain << ' ' << row.key.field
            << ' ' << row.known_count << ' ' << row.group_count << ' '
            << row.extent_mismatch << ' ' << row.lineage_conflict;
        for (std::size_t i = 0u; i < count; ++i)
        {
            const auto& item = row.observations[i];
            if (item.group)
            {
                std::cout << ' ' << *item.group;
            }
            else
            {
                std::cout << (item.index ? " ?" : " -");
            }
        }
        std::cout << '\n';
    }
    return std::cout ? 0 : 6;
}
