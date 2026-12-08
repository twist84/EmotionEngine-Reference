// Original bounded synthetic input adapter for the pinned peer's public analysis interface.
#include "analysis.h"

#include <cstdint>
#include <iostream>
#include <vector>

namespace
{
    constexpr std::uint32_t k_base = 0x00100000;
    constexpr std::uint32_t k_data = 0x00101000;

    template <typename t_range>
    void write_numbers(const t_range& values)
    {
        bool first = true;
        std::cout << '[';
        for (const auto value : values)
        {
            if (!first)
            {
                std::cout << ',';
            }
            std::cout << value;
            first = false;
        }
        std::cout << ']';
    }

    bool read_program(bozo::Program& program)
    {
        unsigned code_count = 0, data_count = 0, symbol_count = 0, entry_count = 0;
        if (!(std::cin >> code_count >> data_count >> symbol_count >> entry_count) ||
            code_count == 0 || code_count > 256 || data_count > 128 ||
            symbol_count > 32 || entry_count > 32)
        {
            return false;
        }

        program.base = k_base;
        program.entry = k_base;
        program.image.resize(k_data - k_base + data_count * 4);
        program.code.push_back({k_base, k_base + code_count * 4, "synthetic"});
        if (data_count != 0)
        {
            program.data.push_back({k_data, k_data + data_count * 4, "synthetic_data"});
        }

        for (unsigned i = 0; i < code_count + data_count; ++i)
        {
            std::uint32_t word = 0;
            if (!(std::cin >> word))
            {
                return false;
            }
            const auto offset = i < code_count ? i * 4 : k_data - k_base + (i - code_count) * 4;
            for (unsigned byte = 0; byte < 4; ++byte)
            {
                program.image[offset + byte] = static_cast<std::uint8_t>(word >> (byte * 8));
            }
        }

        for (unsigned i = 0; i < symbol_count; ++i)
        {
            unsigned word_index = 0, words = 0;
            if (!(std::cin >> word_index >> words) || word_index >= code_count ||
                words == 0 || words > code_count - word_index)
            {
                return false;
            }
            program.symbols.push_back({"original_" + std::to_string(i),
                                       k_base + word_index * 4, words * 4, true});
        }

        for (unsigned i = 0; i < entry_count; ++i)
        {
            unsigned word_index = 0;
            if (!(std::cin >> word_index) || word_index >= code_count)
            {
                return false;
            }
            program.entries.push_back(k_base + word_index * 4);
        }
        return true;
    }
}

int main()
{
    bozo::Program program;
    if (!read_program(program))
    {
        std::cerr << "invalid synthetic input\n";
        return 1;
    }

    bozo::Analysis analysis(program);
    analysis.run();
    std::cout << "{\"symbol_driven\":" << (analysis.stats().symbolDriven ? "true" : "false")
              << ",\"warnings\":" << analysis.stats().warnings.size()
              << ",\"functions\":[";
    bool first_function = true;
    for (const auto& function : analysis.functions())
    {
        if (!first_function)
        {
            std::cout << ',';
        }
        first_function = false;
        std::cout << "{\"start\":" << function.start << ",\"end\":" << function.end
                  << ",\"from_symbol\":" << (function.fromSymbol ? "true" : "false")
                  << ",\"entries\":";
        write_numbers(function.extraEntries);
        std::cout << ",\"returns\":";
        write_numbers(function.returnJr);
        std::cout << ",\"unresolved\":";
        write_numbers(function.unresolvedJr);
        std::cout << ",\"tables\":[";
        bool first_table = true;
        for (const auto& [pc, table] : function.jumpTables)
        {
            if (!first_table)
            {
                std::cout << ',';
            }
            first_table = false;
            std::cout << "{\"pc\":" << pc << ",\"base\":" << table.tableAddress
                      << ",\"slots\":" << (table.slots ? "true" : "false")
                      << ",\"in_place\":" << (table.inPlace ? "true" : "false")
                      << ",\"targets\":";
            write_numbers(table.targets);
            std::cout << '}';
        }
        std::cout << "]}";
    }
    std::cout << "]}\n";
    return 0;
}
