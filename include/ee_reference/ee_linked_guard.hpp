#pragma once

#include <ee_reference/ee_flow.hpp>
#include <ee_reference/ee_index_guard.hpp>
#include <ee_reference/guard_paths.hpp>

namespace ee_reference::analysis
{
enum class e_linked_guard_error
{
    unsupported_file, invalid_coordinate, mapping_failed, invalid_guard, work_limit
};

struct s_linked_guard_observation
{
    s_ee_index_guard guard;
    std::uint64_t guard_file_offset, consumer_file_offset;
    std::uint32_t consumer_word;
    bool direct_flag_definition, consumer_reached;
    std::optional<s_guard_path_result> paths;
    s_ee_flow graph;
    std::size_t mapping_work;
};

namespace detail
{
// A narrow known-effect subset. A write is not assumed to change value,
// but any write to the index invalidates a prior predicate conservatively.
inline std::optional<bool> guard_word_preserves_index(std::uint32_t word,unsigned index)
{
    if (word==0u)
    {
        return true;
    }
    const auto op=word>>26u;
    if (op==9u || op==11u || op==13u)
    {
        return ((word>>16u)&31u)!=index;
    }
    return {};
}
}

// Inspect first arrival at a caller-supplied consumer PC in the linked
// executable image, not its runtime execution. All other unexplained
// boundaries, calls and effects are open; do not assume any return,
// exception continuation, entry ownership or immutable guest memory.
// No guard bound is applied to discovery automatically.
inline std::expected<s_linked_guard_observation,e_linked_guard_error>
observe_linked_index_guard(const elf::c_file& file,std::uint32_t entry,
    std::uint32_t compare_pc,std::uint32_t consumer_pc,
    std::size_t max_nodes=4096u,std::size_t max_mapping_work=16000000u)
{
    using e=e_linked_guard_error;
    if (file.header().kind()!=elf::e_file_kind::executable)
    {
        return std::unexpected(e::unsupported_file);
    }
    if (entry%4u || compare_pc%4u || consumer_pc%4u ||
        compare_pc>0xfffffff0u || consumer_pc==compare_pc ||
        consumer_pc==compare_pc+4u || consumer_pc==compare_pc+8u)
    {
        return std::unexpected(e::invalid_coordinate);
    }
    if (max_nodes==0u || max_nodes>4096u)
    {
        return std::unexpected(e::work_limit);
    }
    const auto cost=std::size_t{file.header().phnum};
    std::size_t work=0u;
    bool exhausted=false;
    const auto charge=[&]()
    {
        if (cost>max_mapping_work-work)
        {
            exhausted=true;
            return false;
        }
        work+=cost;
        return true;
    };
    if (!charge() || !charge())
    {
        return std::unexpected(e::work_limit);
    }
    const auto guard_mapping=map_executable(file,compare_pc,12u);
    const auto consumer_mapping=map_executable(file,consumer_pc,4u);
    if (!guard_mapping || !consumer_mapping)
    {
        return std::unexpected(e::mapping_failed);
    }
    std::array<std::uint32_t,3> words{};
    for (std::size_t i=0u;i<words.size();++i)
    {
        words[i]=elf::detail::u32(guard_mapping->bytes,i*4u);
    }
    const auto guard=observe_ee_index_guard(compare_pc,words);
    if (!guard)
    {
        return std::unexpected(e::invalid_guard);
    }
    std::map<std::uint32_t,std::optional<std::uint32_t>> cache;
    const auto read=[&](std::uint32_t pc)->std::optional<std::uint32_t>
    {
        // Cut exploration before executing the consumer. If it is also
        // needed as a delay slot, the preceding boundary remains open.
        if (pc==consumer_pc)
        {
            return {};
        }
        const auto it=cache.find(pc);
        if (it!=cache.end())
        {
            return it->second;
        }
        if (!charge())
        {
            return {};
        }
        const auto mapping=map_executable(file,pc,4u);
        const auto word=mapping?std::optional<std::uint32_t>{
            elf::detail::u32(mapping->bytes,0u)}:std::nullopt;
        cache.emplace(pc,word);
        return word;
    };
    auto graph=inspect_ee_flow(entry,read,{},max_nodes,e_ee_flow_policy::direct_edges);
    if (exhausted || !graph)
    {
        return std::unexpected(e::work_limit);
    }
    std::map<std::uint32_t,std::size_t> indices;
    for (std::size_t i=0u;i<graph->nodes.size();++i)
    {
        indices.emplace(graph->nodes[i].pc,i);
    }
    const auto branch=indices.find(guard->branch_pc);
    const auto consumer=indices.find(consumer_pc);
    bool direct_definition=branch!=indices.end() && entry!=guard->branch_pc;
    std::size_t definitions=0u;
    for (const auto& node:graph->nodes)
    {
        for (const auto& edge:node.successors)
        {
            if (edge.target==guard->branch_pc)
            {
                if (node.pc==compare_pc && node.word==words[0] &&
                    edge.kind==e_ee_edge::linear && !edge.executes_delay)
                {
                    ++definitions;
                }
                else
                {
                    direct_definition=false;
                }
            }
        }
    }
    direct_definition=direct_definition && definitions==1u;
    std::vector<s_guard_node> nodes(graph->nodes.size());
    std::vector<s_guard_edge> edges;
    std::optional<std::size_t> success_edge;
    for (std::size_t i=0u;i<graph->nodes.size();++i)
    {
        const auto& node=graph->nodes[i];
        if (node.pc==consumer_pc)
        {
            continue;
        }
        bool open=false;
        std::optional<bool> preserves;
        if (node.boundary==e_ee_boundary::linear && node.word)
        {
            preserves=detail::guard_word_preserves_index(*node.word,guard->index_register);
            open=!preserves || node.pc==0xfffffffcu;
        }
        else if (node.boundary==e_ee_boundary::transfer && node.word)
        {
            const auto op=*node.word>>26u;
            const bool conditional=op==4u || op==5u || op==20u || op==21u;
            const bool direct=op==2u || conditional;
            preserves=direct?std::optional<bool>{true}:std::nullopt;
            open=!direct || node.pc>0xfffffff4u;
            if (conditional)
            {
                const auto imm=std::int64_t{*node.word&0xffffu};
                const auto target=std::int64_t{node.pc}+4+
                    (imm-(imm>=32768?65536:0))*4;
                open=open || target<0 || target>0xffffffffLL;
            }
        }
        else
        {
            open=true;
        }
        for (const auto& edge:node.successors)
        {
            bool keep=preserves.value_or(false);
            if (edge.executes_delay)
            {
                const auto delay=node.delay_word?
                    detail::guard_word_preserves_index(*node.delay_word,guard->index_register):
                    std::nullopt;
                open=open || !delay;
                keep=keep && delay.value_or(false);
            }
            if (node.pc==guard->branch_pc && node.word==words[1] &&
                edge.target==guard->success.target &&
                edge.kind==(guard->success.taken?e_ee_edge::taken:e_ee_edge::not_taken) &&
                edge.executes_delay==guard->success.executes_delay)
            {
                success_edge=edges.size();
                keep=keep && direct_definition;
            }
            edges.push_back({i,indices.at(edge.target),keep});
        }
        nodes[i].open_successors=open;
    }
    std::optional<s_guard_path_result> paths;
    if (success_edge && consumer!=indices.end())
    {
        const auto result=inspect_guard_paths(nodes,edges,0u,consumer->second,*success_edge);
        if (!result)
        {
            return std::unexpected(e::work_limit);
        }
        paths=*result;
    }
    return s_linked_guard_observation{*guard,guard_mapping->file_offset,
        consumer_mapping->file_offset,elf::detail::u32(consumer_mapping->bytes,0u),
        direct_definition,consumer!=indices.end(),paths,std::move(*graph),work};
}
}
