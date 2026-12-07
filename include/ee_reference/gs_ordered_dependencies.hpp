#pragma once

#include <ee_reference/gs_storage_overlap.hpp>

#include <expected>

namespace ee_reference::devices
{
struct s_gs_storage_access
{
    const c_gs_storage_footprint* read{};
    const c_gs_storage_footprint* write{};
};

struct s_gs_ordered_dependency
{
    std::size_t earlier,later;
    s_gs_storage_overlap raw,war,waw;
};

enum class e_gs_dependency_error { invalid_access, access_limit, work_limit };

// Compare all ordered operation pairs, even with intervening writes.
// RAW/WAR/WAW are potential dependencies, not reaching definitions.
// Omit read/read pairs and retain conservative block conflicts even if
// exact word bits do not intersect. Borrowed footprints must remain
// valid for the duration of this call; null means no access of that kind.
// No cache state, implicit flush, safe reorder or physical timing.
inline std::expected<std::vector<s_gs_ordered_dependency>,e_gs_dependency_error>
observe_gs_ordered_dependencies(std::span<const s_gs_storage_access> accesses,
    std::size_t max_work=8388608u)
{
    using error=e_gs_dependency_error;
    if (accesses.size()>256u)
    {
        return std::unexpected(error::access_limit);
    }
    for (const auto& access : accesses)
    {
        if (!access.read && !access.write)
        {
            return std::unexpected(error::invalid_access);
        }
    }
    std::vector<s_gs_ordered_dependency> result;
    const auto compare=[&](const c_gs_storage_footprint* a,
        const c_gs_storage_footprint* b,s_gs_storage_overlap& overlap)
    {
        if (!a || !b)
        {
            return true;
        }
        const auto cost=a->pages().size()+a->blocks().size()+b->blocks().size()+
            a->words().size()+b->words().size();
        if (cost>max_work)
        {
            return false;
        }
        max_work-=cost;
        overlap=compare_gs_storage(*a,*b);
        return true;
    };
    for (std::size_t later=1u;later<accesses.size();++later)
    {
        for (std::size_t earlier=0u;earlier<later;++earlier)
        {
            const auto& a=accesses[earlier];
            const auto& b=accesses[later];
            s_gs_ordered_dependency dep{earlier,later,{},{},{}};
            if (!compare(a.write,b.read,dep.raw) ||
                !compare(a.read,b.write,dep.war) ||
                !compare(a.write,b.write,dep.waw))
            {
                return std::unexpected(error::work_limit);
            }
            if (dep.raw.common_blocks || dep.war.common_blocks || dep.waw.common_blocks)
            {
                result.push_back(dep);
            }
        }
    }
    return result;
}
}
