#pragma once

#include <ee_reference/execution_feedback.hpp>

#include <map>

namespace ee_reference::analysis
{
struct s_residency_binding
{
    s_feedback_binding image;
    std::uint32_t base, bytes;
};

struct s_residency_window
{
    std::uint32_t pc, base;
    std::span<const std::uint8_t> code;
};

enum class e_residency_event { load, unload, capture };

struct s_residency_event
{
    e_residency_event kind;
    std::uint64_t image_key, generation;
    std::optional<s_residency_window> window;
};

enum class e_residency_status
{
    missing_identity, inactive, stale_generation, invalid_window,
    outside_range, overlapping_ranges, feedback_checked
};

struct s_residency_observation
{
    std::size_t event_index;
    e_residency_status status;
    std::optional<s_feedback_match> feedback;
};

enum class e_residency_error
{
    incomplete_lifecycle, invalid_binding, invalid_event, invalid_transition, work_limit
};

// Validate a caller-asserted complete, ordered lifecycle in one normalized
// VA space, starting with no active instances. Each key may have only
// one live generation; explicit unload is required before a later load.
// An active range is a supplied claim, not inferred physical residency.
// Even matching bytes do not authenticate the lifecycle or execution.
inline std::expected<std::vector<s_residency_observation>,e_residency_error>
observe_execution_residency(std::span<const s_residency_binding> bindings,
    std::span<const s_residency_event> events,bool complete_lifecycle)
{
    using e=e_residency_error;
    using k=e_residency_event;
    using s=e_residency_status;
    using t_identity=std::pair<std::uint64_t,std::uint64_t>;
    if (!complete_lifecycle)
    {
        return std::unexpected(e::incomplete_lifecycle);
    }
    if (bindings.size()>4096u || events.size()>65536u)
    {
        return std::unexpected(e::work_limit);
    }
    std::map<t_identity,const s_residency_binding*> inventory;
    std::map<std::uint64_t,std::uint64_t> last_generation;
    std::map<std::uint64_t,const s_residency_binding*> active;
    for (const auto& binding:bindings)
    {
        if (!binding.image.image ||
            binding.image.image->header().kind()!=elf::e_file_kind::executable ||
            binding.bytes==0u || binding.base%4u || binding.bytes%4u ||
            std::uint64_t{binding.base}+binding.bytes>0x100000000ULL ||
            !inventory.emplace(t_identity{binding.image.image_key,binding.image.generation},
                &binding).second)
        {
            return std::unexpected(e::invalid_binding);
        }
    }
    std::size_t remaining_work=16000000u,remaining_bytes=16777216u;
    const auto charge=[](std::size_t& remaining,std::size_t work)
    {
        if (work>remaining)
        {
            return false;
        }
        remaining-=work;
        return true;
    };
    std::vector<s_residency_observation> observations;
    for (std::size_t i=0u;i<events.size();++i)
    {
        const auto& event=events[i];
        const auto identity=inventory.find({event.image_key,event.generation});
        const auto resident=active.find(event.image_key);
        if (event.kind==k::load || event.kind==k::unload)
        {
            if (event.window || identity==inventory.end())
            {
                return std::unexpected(e::invalid_event);
            }
            if (event.kind==k::load)
            {
                const auto last=last_generation.find(event.image_key);
                if (resident!=active.end() ||
                    (last!=last_generation.end() && event.generation<=last->second))
                {
                    return std::unexpected(e::invalid_transition);
                }
                active.emplace(event.image_key,identity->second);
                last_generation.insert_or_assign(event.image_key,event.generation);
            }
            else
            {
                if (resident==active.end() || resident->second!=identity->second)
                {
                    return std::unexpected(e::invalid_transition);
                }
                active.erase(resident);
            }
            continue;
        }
        if (event.kind!=k::capture || !event.window)
        {
            return std::unexpected(e::invalid_event);
        }
        const auto& window=*event.window;
        const auto size=window.code.size();
        if (size>1048576u || !charge(remaining_bytes,size))
        {
            return std::unexpected(e::work_limit);
        }
        const auto end=std::uint64_t{window.base}+size;
        s_residency_observation observation{i,s::invalid_window,{}};
        if (size!=0u && size%4u==0u && window.base%4u==0u && window.pc%4u==0u &&
            end<=0x100000000ULL && window.pc>=window.base &&
            std::uint64_t{window.pc}+4u<=end)
        {
            if (identity==inventory.end())
            {
                observation.status=s::missing_identity;
            }
            else if (resident==active.end())
            {
                observation.status=s::inactive;
            }
            else if (resident->second!=identity->second)
            {
                observation.status=s::stale_generation;
            }
            else
            {
                const auto& binding=*resident->second;
                if (window.base<binding.base || end>std::uint64_t{binding.base}+binding.bytes)
                {
                    observation.status=s::outside_range;
                }
                else
                {
                    if (!charge(remaining_work,active.size()))
                    {
                        return std::unexpected(e::work_limit);
                    }
                    bool overlaps=false;
                    for (const auto& item:active)
                    {
                        const auto& other=*item.second;
                        if (item.first!=event.image_key &&
                            std::uint64_t{window.base}<std::uint64_t{other.base}+other.bytes &&
                            std::uint64_t{other.base}<end)
                        {
                            overlaps=true;
                            break;
                        }
                    }
                    if (overlaps)
                    {
                        observation.status=s::overlapping_ranges;
                    }
                    else
                    {
                        if (!charge(remaining_work,binding.image.image->header().phnum))
                        {
                            return std::unexpected(e::work_limit);
                        }
                        observation.status=s::feedback_checked;
                        observation.feedback=match_execution_feedback(
                            std::span(&binding.image,1u),
                            {event.image_key,event.generation,window.pc,window.base,window.code});
                    }
                }
            }
        }
        observations.push_back(std::move(observation));
    }
    return observations;
}
}
