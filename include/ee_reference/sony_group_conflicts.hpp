#pragma once

#include <ee_reference/sony_relocations.hpp>

#include <map>

namespace ee_reference::elf
{
enum class e_sony_group_error
{
    invalid_range, unsupported_record, malformed_group, chain_error,
    invalid_low_site, duplicate_site, work_limit
};

struct s_sony_group_failure
{
    e_sony_group_error kind;
    std::size_t record;
    std::optional<std::uint32_t> site;
    std::optional<std::size_t> previous_record;
    std::optional<e_chain_error> chain;
};

struct s_sony_group_observation
{
    std::size_t record;
    std::uint32_t symbol_field;
    s_mhi16_projection high;
    std::vector<std::uint32_t> following_low_sites;
};

// Bounded, deliberately restricted stream of Sony REL MHI16/ADDEND
// groups and their adjacent same-symbol LO16 records. All observations
// read the same immutable caller-selected address window. Reject any
// duplicate site, even when both projected values would agree. ADDEND
// is data, never a site. LO16 sites are inventoried, not relocated.
// Caller supplies one common base term; no symbol resolution, opcode
// legality, actual loader execution or general relocation ordering.
inline std::expected<std::vector<s_sony_group_observation>,s_sony_group_failure>
observe_sony_group_conflicts(std::span<const s_relocation> entries,
    std::uint32_t range_address,std::span<const std::uint8_t> bytes,
    std::uint32_t base,std::size_t max_records=65536u,std::size_t max_sites=65536u)
{
    using e=e_sony_group_error;
    const auto fail=[](e kind,std::size_t record,
        std::optional<std::uint32_t> site={},
        std::optional<std::size_t> previous={},
        std::optional<e_chain_error> chain={})
    {
        return std::unexpected(s_sony_group_failure{kind,record,site,previous,chain});
    };
    if (bytes.size()>0x100000000ULL-range_address)
    {
        return fail(e::invalid_range,0u);
    }
    if (entries.size()>max_records || entries.size()>65536u || max_sites>65536u)
    {
        return fail(e::work_limit,0u);
    }
    std::map<std::uint32_t,std::size_t> sites;
    std::vector<s_sony_group_observation> result;
    for (std::size_t i=0u;i<entries.size();)
    {
        const auto& first=entries[i];
        if (first.domain!=e_relocation_domain::sony_module ||
            first.type!=sony_mhi16 || first.explicit_addend)
        {
            return fail(e::unsupported_record,i);
        }
        const auto group=observe_erx_mhi16_group(entries,i);
        if (!group)
        {
            return fail(e::malformed_group,i);
        }
        const auto remaining=max_sites-sites.size();
        const auto high=project_mhi16_chain(group->pair,range_address,bytes,base,remaining);
        if (!high)
        {
            return fail(high.error()==e_chain_error::entry_limit?e::work_limit:e::chain_error,
                i,group->pair.first_address,{},high.error());
        }
        for (const auto& word:high->words)
        {
            const auto [previous,inserted]=sites.emplace(word.address,i);
            if (!inserted)
            {
                return fail(e::duplicate_site,i,word.address,previous->second);
            }
        }
        s_sony_group_observation observation{i,first.symbol_field,*high,{}};
        for (std::size_t n=0u;n<group->following_lo16_count;++n)
        {
            const auto index=i+2u+n;
            const auto address=entries[index].offset;
            if (address%4u!=0u || address<range_address ||
                !detail::fits(bytes,address-range_address,4u))
            {
                return fail(e::invalid_low_site,index,address);
            }
            const auto previous=sites.find(address);
            if (previous!=sites.end())
            {
                return fail(e::duplicate_site,index,address,previous->second);
            }
            if (sites.size()==max_sites)
            {
                return fail(e::work_limit,index,address);
            }
            sites.emplace(address,index);
            observation.following_low_sites.push_back(address);
        }
        result.push_back(std::move(observation));
        i+=2u+group->following_lo16_count;
    }
    return result;
}
}
