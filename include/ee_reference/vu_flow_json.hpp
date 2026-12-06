#pragma once

#include <ee_reference/vu_flow.hpp>
#include <ee_reference/version.hpp>

#include <ostream>

namespace ee_reference::analysis
{
inline void write_vu_flow_json(std::ostream& out, const s_vu_flow& graph,
    std::optional<std::size_t> launch_offset = {})
{
    out << "{\"kind\":\"vu_flow_candidates\",\"interchange_version\":" << interchange_version
        << ",\"unit\":\"" << (graph.unit == e_vu_unit::vu0 ? "vu0" : "vu1")
        << "\",\"entry\":" << graph.entry << ",\"launch_offset\":";
    if (launch_offset)
    {
        out << *launch_offset;
    }
    else
    {
        out << "null";
    }
    out << ",\"nodes\":[";
    bool comma = false;
    const auto number = [&](std::optional<std::uint32_t> value)
    {
        if (value)
        {
            out << *value;
        }
        else
        {
            out << "null";
        }
    };
    const auto words = [&](std::optional<s_vu_words> value)
    {
        if (value)
        {
            out << "{\"lower\":" << value->lower << ",\"upper\":" << value->upper << '}';
        }
        else
        {
            out << "null";
        }
    };
    for (const auto& node : graph.nodes)
    {
        if (comma)
        {
            out << ',';
        }
        comma = true;
        out << "{\"pc\":" << node.pc << ",\"boundary\":\"" << vu_boundary_name(node.boundary)
            << "\",\"end_bit\":" << (node.end_bit ? "true" : "false") << ",\"words\":";
        words(node.words);
        out << ",\"delay_pc\":";
        number(node.delay_pc);
        out << ",\"delay_words\":";
        words(node.delay_words);
        out << ",\"direct_target\":";
        number(node.direct_target);
        out << ",\"conditional_fallthrough\":";
        number(node.conditional_fallthrough);
        out << ",\"successors\":[";
        bool separator = false;
        for (const auto successor : node.successors)
        {
            if (separator)
            {
                out << ',';
            }
            separator = true;
            out << successor;
        }
        out << "]}";
    }
    out << "]}\n";
}
}
