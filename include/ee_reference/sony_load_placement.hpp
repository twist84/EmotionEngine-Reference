#pragma once

#include <ee_reference/elf.hpp>

#include <algorithm>
#include <vector>

namespace ee_reference::elf
{
enum class e_sony_placement_error
{
    unsupported_file, work_limit, no_load_segments, address_overflow,
    alignment, overlapping_memory, invalid_entry
};

struct s_sony_placed_segment
{
    std::size_t program_index;
    s_program original;
    std::uint32_t address;
    std::uint64_t file_backed_end, memory_end;
};

struct s_sony_load_placement
{
    std::vector<s_sony_placed_segment> segments;
    std::uint32_t entry;
    std::size_t entry_program;
    std::uint64_t entry_file_offset;
};

// Explicit additive placement candidate for Sony module PT_LOAD VAs.
// This is a restrictive caller-selected policy, not the Sony loader.
// PADDR and other program types remain uninterpreted. Empty load ranges
// are omitted. Refuse overlap including BSS, rather than selecting an
// order. Require one complete aligned file-backed executable entry word.
// No memory allocation, zero-fill, relocation, GP or metadata fixup.
inline std::expected<s_sony_load_placement,e_sony_placement_error>
observe_sony_load_placement(const c_file& file,std::uint32_t base,
    std::size_t max_programs=4096u)
{
    using e=e_sony_placement_error;
    if (!sony_module(file.header().kind()))
    {
        return std::unexpected(e::unsupported_file);
    }
    if (file.header().phnum>max_programs || file.header().phnum>4096u)
    {
        return std::unexpected(e::work_limit);
    }
    constexpr std::uint64_t limit=0x100000000ULL;
    s_sony_load_placement result{};
    for (std::size_t i=0u;i<file.header().phnum;++i)
    {
        const auto p=*file.program(i);
        if (p.type!=pt_load || p.memsz==0u)
        {
            continue;
        }
        const auto start=std::uint64_t{base}+p.vaddr;
        const auto end=start+p.memsz;
        if (start>=limit || end>limit)
        {
            return std::unexpected(e::address_overflow);
        }
        if (p.align>1u && start%p.align!=p.offset%p.align)
        {
            return std::unexpected(e::alignment);
        }
        result.segments.push_back({i,p,static_cast<std::uint32_t>(start),start+p.filesz,end});
    }
    if (result.segments.empty())
    {
        return std::unexpected(e::no_load_segments);
    }
    std::vector<std::size_t> order;
    order.reserve(result.segments.size());
    for (std::size_t i=0u;i<result.segments.size();++i)
    {
        order.push_back(i);
    }
    std::sort(order.begin(),order.end(),[&](std::size_t lhs,std::size_t rhs)
    {
        return result.segments[lhs].address<result.segments[rhs].address;
    });
    for (std::size_t i=1u;i<order.size();++i)
    {
        if (result.segments[order[i]].address<result.segments[order[i-1u]].memory_end)
        {
            return std::unexpected(e::overlapping_memory);
        }
    }
    const auto entry=std::uint64_t{base}+file.header().entry;
    if (entry>=limit || entry%4u!=0u)
    {
        return std::unexpected(e::invalid_entry);
    }
    for (const auto& p:result.segments)
    {
        if ((p.original.flags&1u)!=0u && entry>=p.address &&
            entry+4u<=p.file_backed_end)
        {
            result.entry=static_cast<std::uint32_t>(entry);
            result.entry_program=p.program_index;
            result.entry_file_offset=p.original.offset+entry-p.address;
            return result;
        }
    }
    return std::unexpected(e::invalid_entry);
}
}
