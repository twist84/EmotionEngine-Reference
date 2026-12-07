#pragma once

#include <ee_reference/indirect_dependencies.hpp>
#include <ee_reference/ee_linked_data_flow_json.hpp>

namespace ee_reference::analysis
{
namespace detail
{
inline void indirect_json_constant(std::ostream& out,const std::optional<s_constant>& value)
{
    if (!value)
    {
        out << "null";
        return;
    }
    out << "{\"low_word\":" << value->low_word << ",\"defining_pc\":";
    data_flow_json_number(out,value->origin);
    out << '}';
}

inline void indirect_json_mapping(std::ostream& out,const std::optional<s_indirect_mapped_word>& row)
{
    if (!row)
    {
        out << "null";
        return;
    }
    constexpr std::string_view errors[]{"unsupported_file","invalid_range","ambiguous",
        "not_executable","not_file_backed"};
    out << "{\"address\":" << row->address << ",\"word\":";
    data_flow_json_number(out,row->word);
    out << ",\"program\":";
    data_flow_json_number(out,row->program);
    out << ",\"file_offset\":";
    data_flow_json_number(out,row->file_offset);
    out << ",\"status\":\"" << (row->error ? errors[static_cast<unsigned>(*row->error)] : "mapped") << "\"}";
}

inline const char* indirect_json_bool(bool value)
{
    return value ? "true" : "false";
}
}

inline bool write_indirect_provenance_json(std::ostream& out,const s_indirect_provenance& report)
{
    constexpr std::string_view boundaries[]{"linear","transfer","indirect","stop","missing",
        "missing_delay","complex_delay"};
    out << std::dec << std::noshowpos
        << "{\"kind\":\"ee_linked_indirect_provenance\",\"interchange_version\":" << interchange_version
        << ",\"coordinate_space\":\"linked_virtual_bytes\",\"additional_mapping_work\":"
        << report.additional_mapping_work << ",\"data_flow\":";
    if (!write_ee_linked_data_flow_json(out,report.linked))
    {
        return false;
    }
    out << ",\"sites\":[";
    for (std::size_t i = 0u; i < report.sites.size(); ++i)
    {
        if (i != 0u)
        {
            out << ',';
        }
        const auto& site = report.sites[i];
        out << "{\"pc\":" << site.pc << ",\"word\":" << site.word
            << ",\"source_register\":" << site.source_register << ",\"link\":" << detail::indirect_json_bool(site.link)
            << ",\"usable\":" << detail::indirect_json_bool(site.usable)
            << ",\"boundary\":\"" << boundaries[static_cast<unsigned>(site.boundary)] << "\",\"constant\":";
        detail::indirect_json_constant(out,site.constant);
        out << ",\"constant_target\":";
        detail::indirect_json_mapping(out,site.constant_target);
        out << ",\"receiver\":";
        if (!site.receiver)
        {
            out << "null}";
            continue;
        }
        const auto& receiver = *site.receiver;
        out << "{\"root_register\":" << receiver.shape.root_register << ",\"root\":";
        detail::indirect_json_constant(out,receiver.root);
        out << ",\"dependencies\":[";
        for (std::size_t j = 0u; j < receiver.shape.dependencies.size(); ++j)
        {
            if (j != 0u)
            {
                out << ',';
            }
            const auto& d = receiver.shape.dependencies[j];
            out << "{\"pc\":" << d.pc << ",\"word\":" << d.word
                << ",\"base_register\":" << d.base_register << ",\"result_register\":" << d.result_register
                << ",\"offset\":" << d.offset << ",\"load\":" << detail::indirect_json_bool(d.load) << '}';
        }
        out << "],\"receiver_slot\":";
        detail::indirect_json_mapping(out,receiver.receiver_slot);
        out << ",\"method_slot\":";
        detail::indirect_json_mapping(out,receiver.method_slot);
        out << ",\"target\":";
        detail::indirect_json_mapping(out,receiver.target);
        out << "}}";
    }
    out << "]}\n";
    return static_cast<bool>(out);
}

inline bool write_indirect_dependencies_json(std::ostream& out,
    std::span<const s_indirect_candidate_input> inputs,const s_indirect_dependencies& report)
{
    if (inputs.size() != report.graph.candidates.size() ||
        report.evidence.size() != report.graph.dependencies.size())
    {
        return false;
    }
    constexpr std::string_view candidate_states[]{"retained","excluded_input","excluded_dependency"};
    constexpr std::string_view dependency_states[]{"no_known_target","unique_known_target",
        "ambiguous_known_targets","open_unknown","external_unknown","source_excluded","exhausted_closed"};
    out << std::dec << std::noshowpos
        << "{\"kind\":\"ee_linked_indirect_dependencies\",\"interchange_version\":" << interchange_version
        << ",\"coordinate_space\":\"linked_virtual_bytes\",\"candidates\":[";
    for (std::size_t i = 0u; i < inputs.size(); ++i)
    {
        if (i != 0u)
        {
            out << ',';
        }
        const auto& c = report.graph.candidates[i];
        out << "{\"image\":\"" << inputs[i].image << "\",\"admissible\":"
            << detail::indirect_json_bool(inputs[i].admissible) << ",\"state\":\""
            << candidate_states[static_cast<unsigned>(c.state)] << "\",\"excluding_dependency\":";
        if (c.excluding_dependency == static_cast<std::size_t>(-1))
        {
            out << "null";
        }
        else
        {
            out << c.excluding_dependency;
        }
        out << ",\"possible_cycle\":" << detail::indirect_json_bool(c.possible_cycle) << ",\"provenance\":";
        if (!write_indirect_provenance_json(out,inputs[i].provenance.get()))
        {
            return false;
        }
        out << '}';
    }
    out << "],\"dependencies\":[";
    for (std::size_t i = 0u; i < report.evidence.size(); ++i)
    {
        if (i != 0u)
        {
            out << ',';
        }
        const auto& d = report.evidence[i];
        const auto& state = report.graph.dependencies[i];
        out << "{\"source\":" << d.source << ",\"site\":" << d.site
            << ",\"scope\":\"open\",\"state\":\"" << dependency_states[static_cast<unsigned>(state.state)]
            << "\",\"alternatives\":[";
        for (std::size_t j = 0u; j < d.alternatives.size(); ++j)
        {
            if (j != 0u)
            {
                out << ',';
            }
            const auto& alt = d.alternatives[j];
            out << "{\"candidate\":" << alt.candidate << ",\"constant\":"
                << detail::indirect_json_bool(alt.constant) << ",\"receiver\":"
                << detail::indirect_json_bool(alt.receiver) << '}';
        }
        out << "],\"retained_alternatives\":[";
        for (std::size_t j = 0u; j < state.retained_alternatives.size(); ++j)
        {
            if (j != 0u)
            {
                out << ',';
            }
            out << state.retained_alternatives[j];
        }
        out << "]}";
    }
    out << "]}\n";
    return static_cast<bool>(out);
}
}
