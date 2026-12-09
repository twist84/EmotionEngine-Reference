#pragma once

#include "frame_inventory.hpp"
#include "chunk_partition.hpp"

namespace ee_ida
{
enum class e_frame_scope_review
{
    no_observed_frame_metadata, existing_frame, stack_points, register_variables,
    local_labels, incomplete_evidence
};

inline const char* frame_scope_review_name(e_frame_scope_review status)
{
    using enum e_frame_scope_review;
    switch (status)
    {
    case no_observed_frame_metadata: return "no scoped frame metadata observed; not authorization";
    case existing_frame: return "existing frame or argument metadata requires preservation";
    case stack_points: return "existing SP points require preservation";
    case register_variables: return "existing register variables require preservation";
    case local_labels: return "existing local labels require preservation";
    case incomplete_evidence: return "incomplete frame or candidate evidence";
    }
    return "unknown";
}

struct s_candidate_frame_scope
{
    std::uint32_t entry = 0;
    std::size_t exclusive_points = 0, shared_points = 0, boundary_points = 0;
    std::size_t exclusive_labels = 0, shared_labels = 0;
    std::size_t intersecting_regvars = 0, crossing_regvars = 0, shared_regvars = 0;
    e_frame_scope_review review = e_frame_scope_review::incomplete_evidence;
};

// Attribute only actual old-owner metadata coordinates to selected
// candidate runs. An SP change point at a run boundary may be associated
// with preceding code, not the instruction starting at that address.
// A register-variable lifetime is never a claim of code reachability.
inline std::expected<s_candidate_frame_scope, e_chunk_partition_error> inspect_candidate_frame_scope(
    const s_frame_inventory& frame, const s_owner_coverage& coverage,
    const s_chunk_partition& partition, std::uint32_t selected,
    std::size_t work_limit = max_plan_rows)
{
    work_limit = std::min(work_limit, max_plan_rows);
    if (partition.chunks.size() > max_plan_rows ||
        validate_frame_inventory(frame, coverage) != e_frame_inventory_status::observed)
    {
        return std::unexpected(e_chunk_partition_error::incomplete_walk);
    }
    std::vector<const s_candidate_chunk*> runs;
    std::size_t membership_work = 0;
    for (const auto& run : partition.chunks)
    {
        if (run.parents.size() > max_plan_candidates ||
            run.parents.size() > work_limit - membership_work ||
            run.mapped.end <= run.mapped.begin)
        {
            return std::unexpected(e_chunk_partition_error::work_limit);
        }
        membership_work += run.parents.size();
        if (std::binary_search(run.parents.begin(), run.parents.end(), selected))
        {
            runs.push_back(&run);
        }
    }
    work_limit -= membership_work;
    if (runs.empty())
    {
        return std::unexpected(e_chunk_partition_error::incomplete_walk);
    }
    std::sort(runs.begin(), runs.end(), [](const auto* a, const auto* b)
        { return a->mapped.begin < b->mapped.begin; });
    for (std::size_t i = 1; i < runs.size(); ++i)
    {
        if (runs[i - 1]->mapped.end > runs[i]->mapped.begin)
        {
            return std::unexpected(e_chunk_partition_error::mapping_conflict);
        }
    }
    const auto first_at_or_after = [&](std::uint64_t ea)
    {
        return std::lower_bound(runs.begin(), runs.end(), ea,
            [](const auto* run, std::uint64_t address) { return run->mapped.end <= address; });
    };
    s_candidate_frame_scope result{};
    result.entry = selected;
    for (const auto& point : frame.points)
    {
        if (work_limit == 0)
        {
            return std::unexpected(e_chunk_partition_error::work_limit);
        }
        --work_limit;
        const auto found = first_at_or_after(point.ea);
        const bool at_end = found != runs.begin() && (*std::prev(found))->mapped.end == point.ea;
        const bool at_start = found != runs.end() && (*found)->mapped.begin == point.ea;
        if (at_end || at_start)
        {
            ++result.boundary_points;
        }
        else if (found != runs.end() && (*found)->mapped.begin < point.ea)
        {
            if ((*found)->parents.size() > 1u)
            {
                ++result.shared_points;
            }
            else
            {
                ++result.exclusive_points;
            }
        }
    }
    for (const auto& label : frame.labels)
    {
        if (work_limit == 0)
        {
            return std::unexpected(e_chunk_partition_error::work_limit);
        }
        --work_limit;
        const auto found = first_at_or_after(label.ea);
        if (found != runs.end() && (*found)->mapped.begin <= label.ea)
        {
            if ((*found)->parents.size() > 1u)
            {
                ++result.shared_labels;
            }
            else
            {
                ++result.exclusive_labels;
            }
        }
    }
    for (const auto& variable : frame.regvars)
    {
        if (work_limit == 0)
        {
            return std::unexpected(e_chunk_partition_error::work_limit);
        }
        --work_limit;
        std::uint64_t covered = 0;
        bool shared = false;
        for (auto found = first_at_or_after(variable.range.begin);
            found != runs.end() && (*found)->mapped.begin < variable.range.end; ++found)
        {
            if (work_limit == 0)
            {
                return std::unexpected(e_chunk_partition_error::work_limit);
            }
            --work_limit;
            const auto begin = std::max(variable.range.begin, (*found)->mapped.begin);
            const auto end = std::min(variable.range.end, (*found)->mapped.end);
            covered += end - begin;
            shared = shared || (*found)->parents.size() > 1u;
        }
        if (covered != 0)
        {
            ++result.intersecting_regvars;
            result.crossing_regvars += covered != variable.range.end - variable.range.begin ? 1u : 0u;
            result.shared_regvars += shared ? 1u : 0u;
        }
    }
    using enum e_frame_scope_review;
    if (!partition.incomplete_entries.empty())
    {
        result.review = incomplete_evidence;
    }
    else if (frame.frame_id || frame.locals || frame.saved || frame.purged_args ||
        frame.frame_pointer_delta)
    {
        result.review = existing_frame;
    }
    else if (!frame.points.empty())
    {
        result.review = stack_points;
    }
    else if (!frame.regvars.empty())
    {
        result.review = register_variables;
    }
    else if (!frame.labels.empty())
    {
        result.review = local_labels;
    }
    else
    {
        result.review = no_observed_frame_metadata;
    }
    return result;
}
}
