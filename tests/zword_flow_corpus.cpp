#include <ee_reference/ee_flow.hpp>

#include <charconv>
#include <iostream>
#include <sstream>
#include <string>
#include <set>

namespace a = ee_reference::analysis;

static std::optional<std::uint32_t> hex_word(std::string_view value)
{
    std::uint32_t word = 0;
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), word, 16);
    if (error != std::errc{} || end != value.data() + value.size())
    {
        return {};
    }
    return word;
}

int main()
{
    std::set<std::string> names;
    for (std::string line; std::getline(std::cin, line);)
    {
        if (line.size() > 4096 || names.size() >= 64)
        {
            return 1;
        }
        std::istringstream input(line);
        std::string name, token;
        if (!(input >> name >> token) || !names.insert(name).second ||
            name.find_first_not_of("abcdefghijklmnopqrstuvwxyz_0123456789") != std::string::npos)
        {
            return 2;
        }
        const auto entry = hex_word(token);
        if (!entry || *entry > 0xfffffe00u || *entry % 4u != 0)
        {
            return 3;
        }
        std::map<std::uint32_t, std::uint32_t> words;
        std::uint32_t pc = *entry;
        for (unsigned count = 0; input >> token; ++count, pc += 4u)
        {
            if (count >= 64)
            {
                return 4;
            }
            if (token != "-")
            {
                const auto word = hex_word(token);
                if (!word || token.size() != 8)
                {
                    return 5;
                }
                words.emplace(pc, *word);
            }
        }
        if (!words.contains(*entry))
        {
            return 6;
        }
        const auto read = [&](std::uint32_t address) -> std::optional<std::uint32_t>
        {
            const auto it = words.find(address);
            return it == words.end() ? std::nullopt : std::optional{it->second};
        };
        for (const auto policy : {a::e_ee_flow_policy::direct_edges, a::e_ee_flow_policy::intraprocedural_candidates})
        {
            const auto graph = a::inspect_ee_flow(*entry, read, {}, 64, policy);
            if (!graph)
            {
                return 7;
            }
            std::cout << "{\"case\":\"" << name << "\",\"policy\":" << static_cast<unsigned>(policy) << ",\"entry\":" << *entry << ",\"nodes\":[";
            const char* separator = "";
            for (const auto& node : graph->nodes)
            {
                std::cout << separator << "{\"pc\":" << node.pc << ",\"word\":";
                if (node.word)
                {
                    std::cout << *node.word;
                }
                else
                {
                    std::cout << "null";
                }
                std::cout << ",\"boundary\":" << static_cast<unsigned>(node.boundary) << ",\"likely\":" << (node.transfer.likely ? "true" : "false") << ",\"link\":" << (node.transfer.link ? "true" : "false") << ",\"delay_pc\":";
                if (node.delay_pc)
                {
                    std::cout << *node.delay_pc;
                }
                else
                {
                    std::cout << "null";
                }
                std::cout << ",\"edges\":[";
                const char* edge_separator = "";
                for (const auto& edge : node.successors)
                {
                    std::cout << edge_separator << "[" << edge.target << "," << static_cast<unsigned>(edge.kind) << "," << (edge.executes_delay ? "true" : "false") << "]";
                    edge_separator = ",";
                }
                std::cout << "]}";
                separator = ",";
            }
            std::cout << "]}\n";
        }
    }
    return names.empty() || !std::cout ? 8 : 0;
}
