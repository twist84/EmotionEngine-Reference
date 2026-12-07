#pragma once

#include <ee_reference/pointer_entries.hpp>

namespace ee_reference::analysis
{
enum class e_wide_pointer_error { entry_limit, invalid_entry, source_order, family_limit };

// Opt-in observation over already mapped raw pointer rows. Existing
// narrow families and default discovery are not altered. Source section,
// program and file-coordinate continuity are required independently.
inline std::expected<std::vector<s_pointer_family>,e_wide_pointer_error>
observe_wide_pointer_families(std::span<const s_pointer_entry> entries)
{
    using e=e_wide_pointer_error;
    constexpr std::size_t limit=65536u;
    const auto n=entries.size();
    if (n>limit)
    {
        return std::unexpected(e::entry_limit);
    }
    for (std::size_t i=0u;i<n;++i)
    {
        const auto& row=entries[i];
        if ((row.source_address & 3u)!=0u || row.target==0u || (row.target & 3u)!=0u)
        {
            return std::unexpected(e::invalid_entry);
        }
        if (i!=0u)
        {
            const auto& previous=entries[i-1u];
            if (previous.source_section>row.source_section ||
                (previous.source_section==row.source_section &&
                    previous.source_address>=row.source_address))
            {
                return std::unexpected(e::source_order);
            }
        }
    }
    std::vector<s_pointer_family> result;
    // Maximal chains at each wide stride, excluding already identified
    // dense runs. Other pointer rows between members are not barriers.
    for (std::uint32_t stride=36u;stride<=64u;stride+=4u)
    {
        std::vector<std::size_t> next(n,n);
        std::vector<bool> has_previous(n,false);
        std::size_t j=0u;
        for (std::size_t i=0u;i<n;++i)
        {
            const auto& row=entries[i];
            if (row.run_address)
            {
                continue;
            }
            const auto wanted=std::uint64_t{row.source_address}+stride;
            for (;j<n && (entries[j].source_section<row.source_section ||
                (entries[j].source_section==row.source_section && entries[j].source_address<wanted));++j)
            {
            }
            if (j<n)
            {
                const auto& following=entries[j];
                if (!following.run_address && following.source_section==row.source_section &&
                    following.source_program==row.source_program && following.source_address==wanted &&
                    following.source_file_offset>=row.source_file_offset &&
                    following.source_file_offset-row.source_file_offset==stride)
                {
                    next[i]=j;
                    has_previous[j]=true;
                }
            }
        }
        for (std::size_t i=0u;i<n;++i)
        {
            if (has_previous[i] || next[i]==n)
            {
                continue;
            }
            const auto& first=entries[i];
            std::size_t rows=1u;
            bool distinct=false;
            for (auto k=next[i];k!=n;k=next[k])
            {
                ++rows;
                distinct|=entries[k].target!=first.target;
            }
            if (rows>=3u && distinct)
            {
                if (result.size()>=limit)
                {
                    return std::unexpected(e::family_limit);
                }
                result.push_back({first.source_section,first.source_program,
                    first.source_address,stride,first.source_file_offset,rows});
            }
        }
    }
    return result;
}
}
