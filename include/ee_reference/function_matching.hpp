#pragma once

#include <ee_reference/function_fingerprint.hpp>
#include <ee_reference/symbol_ranges.hpp>

#include <map>

namespace ee_reference::analysis
{
// Cross-object symbol names are not linked addresses. Only undefined
// nonempty global/weak names receive a named-external comparison.
enum class e_target_evidence
{
    no_relocations, matching_external_names, differing_external_names, unresolved
};

constexpr std::string_view target_evidence_name(e_target_evidence value)
{
    switch (value)
    {
    case e_target_evidence::no_relocations: return "no_relocations";
    case e_target_evidence::matching_external_names: return "matching_external_names";
    case e_target_evidence::differing_external_names: return "differing_external_names";
    case e_target_evidence::unresolved: return "unresolved";
    }
    return "unknown";
}

struct s_target_comparison
{
    e_target_evidence evidence = e_target_evidence::no_relocations;
    std::size_t same_names = 0u, different_names = 0u, unresolved = 0u;
    std::size_t different_explicit_addends = 0u, mixed_addend_forms = 0u,
        implicit_fields_differ = 0u;
};

inline bool named_external(const s_fingerprint_relocation& r)
{
    const auto binding = r.symbol_info >> 4u;
    return r.symbol_section == 0u && (binding == 1u || binding == 2u) &&
        !r.symbol_name.empty();
}

// Only compare aligned relocation sites for equal structural shape.
// Even matching names/addends do not establish binding or semantics.
inline s_target_comparison compare_fingerprint_targets(
    const s_function_fingerprint& a,const s_function_fingerprint& b)
{
    s_target_comparison result;
    if (!compare_function_fingerprints(a,b).same_relocation_shape)
    {
        result.evidence = e_target_evidence::unresolved;
        return result;
    }
    for (std::size_t i=0u;i<a.words.size();++i)
    {
        const auto& x=a.words[i];
        const auto& y=b.words[i];
        if (!x.relocation && !y.relocation)
        {
            continue;
        }
        if (!x.relocation || !y.relocation)
        {
            ++result.unresolved;
            continue;
        }
        const auto& l=*x.relocation;
        const auto& r=*y.relocation;
        if (named_external(l) && named_external(r))
        {
            if (l.symbol_name==r.symbol_name)
            {
                ++result.same_names;
            }
            else
            {
                ++result.different_names;
            }
        }
        else
        {
            ++result.unresolved;
        }
        const auto la=l.record.explicit_addend, ra=r.record.explicit_addend;
        if (la && ra)
        {
            result.different_explicit_addends+=*la!=*ra?1u:0u;
        }
        else if (la.has_value()!=ra.has_value())
        {
            ++result.mixed_addend_forms;
        }
        else
        {
            result.implicit_fields_differ+=(x.raw&x.mask)!=(y.raw&y.mask)?1u:0u;
        }
    }
    if (result.different_names)
    {
        result.evidence=e_target_evidence::differing_external_names;
    }
    else if (result.unresolved)
    {
        result.evidence=e_target_evidence::unresolved;
    }
    else if (result.same_names)
    {
        result.evidence=e_target_evidence::matching_external_names;
    }
    return result;
}

struct s_function_match_limits
{
    s_symbol_range_limits symbols{};
    std::size_t ranges=4096u, words=262144u, section_work=16000000u,
        relocation_work=4000000u, relocation_name_bytes=4194304u,
        candidate_pairs=1000000u, comparison_work=16000000u, matches=65536u;
};

enum class e_function_match_error { unsupported_file, malformed_symbols, work_limit };

struct s_indexed_function
{
    std::size_t symbol_record;
    std::optional<s_function_fingerprint> fingerprint;
    std::optional<e_fingerprint_error> error;
};

struct s_function_match_side
{
    s_symbol_ranges symbols;
    std::vector<s_indexed_function> functions;
};

struct s_function_match
{
    std::size_t left,right; // function indexes, not symbol or section indexes
    bool same_raw_words;
    s_target_comparison targets;
};

struct s_function_matches
{
    s_function_match_side left,right;
    std::size_t candidate_pairs=0u;
    std::vector<s_function_match> matches;
};

// Aggregate precharge before each fingerprint: all section scans and all
// relocation entries targeting its section, even if outside its range.
// No per-function limit reset can evade the shared work limits.
inline std::expected<s_function_match_side,e_function_match_error> index_declared_functions(
    const elf::c_file& file,s_function_match_limits& limits)
{
    using e=e_function_match_error;
    if (file.header().kind()!=elf::e_file_kind::relocatable)
    {
        return std::unexpected(e::unsupported_file);
    }
    auto symbols=observe_symbol_ranges(file,limits.symbols);
    if (!symbols)
    {
        return std::unexpected(symbols.error()==e_symbol_range_error::work_limit?
            e::work_limit:e::malformed_symbols);
    }
    s_function_match_side result{std::move(*symbols),{}};
    // Cache section relocation counts once; malformed streams are still
    // diagnosed by the fingerprint API, not normalized as absent.
    std::map<std::size_t,std::size_t> relocation_counts;
    const auto section_count=std::size_t{file.header().shnum};
    if (section_count>limits.section_work)
    {
        return std::unexpected(e::work_limit);
    }
    limits.section_work-=section_count;
    for (std::size_t i=1u;i<section_count;++i)
    {
        const auto section=*file.section(i);
        if (section.type==elf::sht_rel || section.type==elf::sht_rela)
        {
            const auto count=file.relocation_count(i);
            if (count)
            {
                auto& n=relocation_counts[section.info];
                if (*count>limits.relocation_work || n>limits.relocation_work-*count)
                {
                    return std::unexpected(e::work_limit);
                }
                n+=*count;
            }
        }
    }
    for (std::size_t i=0u;i<result.symbols.records.size();++i)
    {
        const auto& r=result.symbols.records[i];
        if (r.status!=e_symbol_range_status::declared_range)
        {
            continue;
        }
        const auto words=r.size/4u;
        const auto rels=relocation_counts[r.section];
        if (limits.ranges==0u || words>limits.words || section_count>limits.section_work ||
            rels>limits.relocation_work)
        {
            return std::unexpected(e::work_limit);
        }
        --limits.ranges;
        limits.words-=words;
        limits.section_work-=section_count;
        limits.relocation_work-=rels;
        auto f=fingerprint_function_range(file,r.section,*r.section_offset,r.size,
            words,rels,limits.relocation_name_bytes);
        if (!f)
        {
            if (f.error()==e_fingerprint_error::work_limit)
            {
                return std::unexpected(e::work_limit);
            }
            result.functions.push_back({i,{},f.error()});
            continue;
        }
        for (const auto& w:f->words)
        {
            if (w.relocation)
            {
                limits.relocation_name_bytes-=w.relocation->symbol_name.size();
            }
        }
        result.functions.push_back({i,std::move(*f),{}});
    }
    return result;
}

inline std::expected<s_function_matches,e_function_match_error> match_declared_functions(
    const elf::c_file& left,const elf::c_file& right,s_function_match_limits limits={})
{
    using e=e_function_match_error;
    auto l=index_declared_functions(left,limits);
    if (!l)
    {
        return std::unexpected(l.error());
    }
    auto r=index_declared_functions(right,limits);
    if (!r)
    {
        return std::unexpected(r.error());
    }
    s_function_matches result{std::move(*l),std::move(*r),0u,{}};
    std::map<std::uint64_t,std::vector<std::size_t>> index;
    for (std::size_t j=0u;j<result.right.functions.size();++j)
    {
        if (const auto& f=result.right.functions[j].fingerprint)
        {
            index[f->shape_hash].push_back(j);
        }
    }
    for (std::size_t i=0u;i<result.left.functions.size();++i)
    {
        const auto& f=result.left.functions[i].fingerprint;
        if (!f)
        {
            continue;
        }
        const auto found=index.find(f->shape_hash);
        if (found==index.end())
        {
            continue;
        }
        for (const auto j:found->second)
        {
            const auto& other=*result.right.functions[j].fingerprint;
            if (limits.candidate_pairs==0u || f->words.size()>limits.comparison_work)
            {
                return std::unexpected(e::work_limit);
            }
            --limits.candidate_pairs;
            ++result.candidate_pairs;
            limits.comparison_work-=f->words.size();
            const auto shape=compare_function_fingerprints(*f,other);
            if (!shape.same_relocation_shape)
            {
                continue;
            }
            if (result.matches.size()>=limits.matches || f->words.size()>limits.comparison_work)
            {
                return std::unexpected(e::work_limit);
            }
            limits.comparison_work-=f->words.size();
            result.matches.push_back({i,j,shape.same_raw_words,compare_fingerprint_targets(*f,other)});
        }
    }
    return result;
}
}
