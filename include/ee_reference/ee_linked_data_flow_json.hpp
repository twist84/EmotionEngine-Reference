#pragma once

#include <ee_reference/ee_linked_data_flow.hpp>
#include <ee_reference/version.hpp>

#include <ostream>

namespace ee_reference::analysis
{
namespace detail
{
template<typename t_number>
inline void data_flow_json_number(std::ostream& out, const std::optional<t_number>& value)
{
    if (value)
    {
        out << *value;
    }
    else
    {
        out << "null";
    }
}

inline void data_flow_json_address(std::ostream& out, const std::optional<s_address_hint>& hint)
{
    if (!hint)
    {
        out << "null";
        return;
    }
    out << "{\"access\":\"" << (hint->access == e_address_access::load ? "load" : "store")
        << "\",\"base\":" << hint->base << ",\"reg\":" << hint->reg
        << ",\"width_bytes\":" << hint->width << ",\"address_low_word\":" << hint->address
        << ",\"instruction_pc\":" << hint->origin
        << ",\"partial\":" << (hint->partial ? "true" : "false") << '}';
}
}

inline bool write_ee_linked_data_flow_json(std::ostream& out, const s_ee_linked_data_flow& result)
{
    const auto& flow = result.flow;
    if (flow.nodes.size() != flow.graph.nodes.size())
    {
        return false;
    }
    const auto number = [&out](const auto& value)
    {
        detail::data_flow_json_number(out, value);
    };
    constexpr std::string_view boundaries[]{"linear", "transfer", "indirect", "stop",
        "missing", "missing_delay", "complex_delay"};
    constexpr std::string_view transfers[]{"linear", "jump", "call", "conditional", "indirect", "stop"};
    constexpr std::string_view edges[]{"linear", "taken", "not_taken", "call_target", "call_return_candidate"};
    constexpr std::string_view errors[]{"unsupported_file", "invalid_range", "ambiguous",
        "not_executable", "not_file_backed"};
    out << std::dec << std::noshowpos
        << "{\"kind\":\"ee_linked_low_word_data_flow\",\"interchange_version\":" << interchange_version
        << ",\"coordinate_space\":\"linked_virtual_bytes\",\"entry\":" << flow.graph.entry << ",\"gp_seed\":";
    number(flow.graph.gp_seed);
    out << ",\"work\":" << flow.work << ",\"mapping_work\":" << result.mapping_work << ",\"mappings\":[";
    bool comma = false;
    for (const auto& row : result.mappings)
    {
        if (comma)
        {
            out << ',';
        }
        comma = true;
        out << "{\"pc\":" << row.pc << ",\"word\":";
        number(row.word);
        out << ",\"program\":";
        number(row.program);
        out << ",\"file_offset\":";
        number(row.file_offset);
        out << ",\"status\":\"" << (row.error ? errors[static_cast<unsigned>(*row.error)] : "mapped") << "\"}";
    }
    out << "],\"nodes\":[";
    for (std::size_t i = 0; i < flow.nodes.size(); ++i)
    {
        if (i != 0)
        {
            out << ',';
        }
        const auto& node = flow.graph.nodes[i];
        const auto& facts = flow.nodes[i];
        out << "{\"pc\":" << node.pc << ",\"word\":";
        number(node.word);
        out << ",\"boundary\":\"" << boundaries[static_cast<unsigned>(node.boundary)]
            << "\",\"transfer\":\"" << transfers[static_cast<unsigned>(node.transfer.kind)]
            << "\",\"likely\":" << (node.transfer.likely ? "true" : "false")
            << ",\"link\":" << (node.transfer.link ? "true" : "false") << ",\"delay_pc\":";
        number(node.delay_pc);
        out << ",\"delay_word\":";
        number(node.delay_word);
        out << ",\"direct_target\":";
        number(node.transfer.target);
        out << ",\"source_register\":";
        number(node.transfer.source_register);
        out << ",\"incoming\":";
        if (!facts.incoming)
        {
            out << "null";
        }
        else
        {
            out << '[';
            bool reg_comma = false;
            for (unsigned reg = 0; reg < facts.incoming->size(); ++reg)
            {
                const auto& value = (*facts.incoming)[reg];
                if (!value)
                {
                    continue;
                }
                if (reg_comma)
                {
                    out << ',';
                }
                reg_comma = true;
                out << "{\"reg\":" << reg << ",\"low_word\":" << value->low_word << ",\"defining_pc\":";
                number(value->origin);
                out << '}';
            }
            out << ']';
        }
        out << ",\"address\":";
        detail::data_flow_json_address(out, facts.address);
        out << ",\"delay_address\":";
        detail::data_flow_json_address(out, facts.delay_address);
        out << ",\"successors\":[";
        bool edge_comma = false;
        for (const auto& edge : node.successors)
        {
            if (edge_comma)
            {
                out << ',';
            }
            edge_comma = true;
            out << "{\"target\":" << edge.target << ",\"kind\":\"" << edges[static_cast<unsigned>(edge.kind)]
                << "\",\"executes_delay\":" << (edge.executes_delay ? "true" : "false")
                << ",\"traversed\":" << (traversed_ee_edge(edge.kind,
                    e_ee_flow_policy::intraprocedural_candidates) ? "true" : "false") << '}';
        }
        out << "]}";
    }
    out << "]}\n";
    return static_cast<bool>(out);
}
}
