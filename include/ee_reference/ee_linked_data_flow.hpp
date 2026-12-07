#pragma once

#include <ee_reference/ee_data_flow.hpp>

namespace ee_reference::analysis
{
struct s_ee_word_mapping
{
    std::uint32_t pc;
    std::optional<std::uint32_t> word;
    std::optional<std::size_t> program;
    std::optional<std::uint64_t> file_offset;
    std::optional<e_mapping_error> error;
};

struct s_ee_linked_data_flow
{
    s_ee_data_flow flow;
    std::vector<s_ee_word_mapping> mappings;
    std::size_t mapping_work;
};

enum class e_ee_linked_data_flow_error
{
    unsupported_file, invalid_entry, unmapped_entry, node_limit, work_limit, mapping_limit
};

// Inspect the linked file image only. Never apply relocations or assume
// that the loaded runtime image equals these bytes. Each unique word
// read costs one scan of all program headers, including non-X PT_LOADs.
inline std::expected<s_ee_linked_data_flow, e_ee_linked_data_flow_error>
inspect_ee_linked_data_flow(const elf::c_file& file, std::uint32_t entry,
    std::optional<std::uint32_t> gp = {}, std::size_t max_nodes = 4096,
    std::size_t max_work = 65536, std::size_t max_mapping_work = 16000000)
{
    using e = e_ee_linked_data_flow_error;
    if (file.header().kind() != elf::e_file_kind::executable)
    {
        return std::unexpected(e::unsupported_file);
    }
    if (entry % 4u != 0)
    {
        return std::unexpected(e::invalid_entry);
    }
    const auto cost = std::size_t{file.header().phnum};
    std::size_t work = 0;
    bool exhausted = false;
    std::map<std::uint32_t, s_ee_word_mapping> mappings;
    const auto read = [&](std::uint32_t pc) -> std::optional<std::uint32_t>
    {
        const auto existing = mappings.find(pc);
        if (existing != mappings.end())
        {
            return existing->second.word;
        }
        if (max_mapping_work - work < cost)
        {
            exhausted = true;
            return {};
        }
        work += cost;
        const auto mapping = map_executable(file, pc, 4);
        s_ee_word_mapping row{pc, {}, {}, {}, {}};
        if (mapping)
        {
            row.word = elf::detail::u32(mapping->bytes, 0);
            row.program = mapping->program_index;
            row.file_offset = mapping->file_offset;
        }
        else
        {
            row.error = mapping.error();
        }
        const auto word = row.word;
        mappings.emplace(pc, std::move(row));
        return word;
    };
    const auto first = read(entry);
    if (exhausted)
    {
        return std::unexpected(e::mapping_limit);
    }
    if (!first)
    {
        return std::unexpected(e::unmapped_entry);
    }
    auto flow = inspect_ee_data_flow(entry, read, gp, max_nodes, max_work);
    if (exhausted)
    {
        return std::unexpected(e::mapping_limit);
    }
    if (!flow)
    {
        switch (flow.error())
        {
        case e_ee_data_flow_error::invalid_entry: return std::unexpected(e::invalid_entry);
        case e_ee_data_flow_error::node_limit: return std::unexpected(e::node_limit);
        case e_ee_data_flow_error::work_limit: return std::unexpected(e::work_limit);
        }
        return std::unexpected(e::work_limit);
    }
    s_ee_linked_data_flow result{std::move(*flow), {}, work};
    result.mappings.reserve(mappings.size());
    for (auto& item : mappings)
    {
        result.mappings.push_back(std::move(item.second));
    }
    return result;
}
}
