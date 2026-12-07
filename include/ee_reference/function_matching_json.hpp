#pragma once

#include <ee_reference/function_matching.hpp>
#include <ee_reference/function_fingerprint_json.hpp>

namespace ee_reference::analysis
{
inline bool write_function_matches_json(std::ostream& out,const s_function_matches& result)
{
    const auto side=[&](const s_function_match_side& s)
    {
        out << "{\"symbols_examined\":" << s.symbols.symbols_examined
            << ",\"symbol_records\":" << s.symbols.records.size() << ",\"functions\":[";
        for (std::size_t i=0u;i<s.functions.size();++i)
        {
            const auto& f=s.functions[i];
            const auto& symbol=s.symbols.records[f.symbol_record];
            if (i)
            {
                out << ',';
            }
            out << "{\"symbol_record\":" << f.symbol_record << ",\"table\":" << symbol.table
                << ",\"index\":" << symbol.index << ",\"name_hex\":";
            elf::json_detail::name_hex(out,symbol.name);
            out << ",\"section\":" << symbol.section << ",\"offset\":" << *symbol.section_offset
                << ",\"size\":" << symbol.size << ",\"fingerprint_error\":";
            if (f.error)
            {
                out << static_cast<unsigned>(*f.error);
            }
            else
            {
                out << "null";
            }
            out << ",\"fingerprint\":";
            if (f.fingerprint)
            {
                write_function_fingerprint_json(out,*f.fingerprint);
            }
            else
            {
                out << "null";
            }
            out << '}';
        }
        out << "]}";
    };
    out << std::dec << std::noshowpos
        << "{\"kind\":\"function_range_matches\",\"interchange_version\":" << interchange_version
        << ",\"candidate_pairs\":" << result.candidate_pairs << ",\"left\":";
    side(result.left);
    out << ",\"right\":";
    side(result.right);
    out << ",\"matches\":[";
    for (std::size_t i=0u;i<result.matches.size();++i)
    {
        const auto& m=result.matches[i];
        const auto& t=m.targets;
        if (i)
        {
            out << ',';
        }
        out << "{\"left\":" << m.left << ",\"right\":" << m.right
            << ",\"same_raw_words\":" << (m.same_raw_words?"true":"false")
            << ",\"same_relocation_shape\":true,\"target_evidence\":\""
            << target_evidence_name(t.evidence) << "\",\"same_names\":" << t.same_names
            << ",\"different_names\":" << t.different_names << ",\"unresolved\":" << t.unresolved
            << ",\"different_explicit_addends\":" << t.different_explicit_addends
            << ",\"mixed_addend_forms\":" << t.mixed_addend_forms
            << ",\"implicit_fields_differ\":" << t.implicit_fields_differ << '}';
    }
    out << "]}\n";
    return static_cast<bool>(out);
}
}
