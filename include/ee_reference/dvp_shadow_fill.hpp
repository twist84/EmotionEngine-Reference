#pragma once

#include <ee_reference/dvp.hpp>

namespace ee_reference::elf
{
enum class e_dvp_shadow_error { invalid_section, unavailable_bytes, work_limit };

struct s_dvp_shadow_fill
{
    std::size_t section_index;
    std::uint32_t file_offset,section_address,flags,size;
    std::optional<std::uint8_t> uniform_byte;
    std::size_t nonzero_bytes;
    std::optional<std::size_t> first_nonuniform_offset;
};

// Observe the shadow section's own file bytes, never the VU payload.
// No assumption about assembler, VMA, runtime contents or fill origin.
inline std::expected<s_dvp_shadow_fill,e_dvp_shadow_error> observe_dvp_shadow_fill(
    const c_file& file,std::size_t index,std::size_t max_bytes=1048576u)
{
    using e=e_dvp_shadow_error;
    const auto section=file.section(index);
    if (!section || section->type!=sht_dvp_overlay)
    {
        return std::unexpected(e::invalid_section);
    }
    if (section->size>max_bytes)
    {
        return std::unexpected(e::work_limit);
    }
    const auto bytes=file.section_bytes(index);
    if (!bytes || bytes->size()!=section->size)
    {
        return std::unexpected(e::unavailable_bytes);
    }
    s_dvp_shadow_fill result{index,section->offset,section->addr,
        section->flags,section->size,{},0u,{}};
    if (!bytes->empty())
    {
        const auto first=bytes->front();
        result.uniform_byte=first;
        for (std::size_t i=0u;i<bytes->size();++i)
        {
            const auto value=(*bytes)[i];
            result.nonzero_bytes+=value!=0u?1u:0u;
            if (value!=first && !result.first_nonuniform_offset)
            {
                result.first_nonuniform_offset=i;
                result.uniform_byte.reset();
            }
        }
    }
    return result;
}
}
