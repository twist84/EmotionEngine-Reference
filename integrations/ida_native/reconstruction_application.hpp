#pragma once

#include "reconstruction_review.hpp"

namespace ee_ida
{
enum class e_application_status
{
    refused, stale, shrink_failed, shrink_unverified, occupied,
    create_failed, create_unverified, final_unverified, complete
};

inline const char* application_status_name(e_application_status value)
{
    using enum e_application_status;
    switch (value)
    {
    case refused: return "not confirmed or invalid partition";
    case stale: return "pre-application revalidation failed";
    case shrink_failed: return "IDA refused shortening the original";
    case shrink_unverified: return "retained boundary could not be verified";
    case occupied: return "replacement range not verified unoccupied";
    case create_failed: return "IDA refused replacement creation";
    case create_unverified: return "replacement boundary could not be verified";
    case final_unverified: return "final partition or observed metadata differs";
    case complete: return "verified partition";
    }
    return "unknown";
}

struct s_application_result
{
    e_application_status status = e_application_status::refused;
    bool mutation_attempted = false;
    std::size_t verified_ranges = 0;
    std::optional<s_idb_range> failed_range;
};

// The original function is shortened in place, never deleted. No rollback
// is implied: a failed mutation callback can have changed the database.
// Callbacks are synchronous and must operate on exact ranges; no guessed ends.
// The caller is responsible for user confirmation, metadata policy, live
// revalidation, and checking unrelated database state.
template<typename t_revalidate, typename t_shrink, typename t_unoccupied,
    typename t_create, typename t_verify, typename t_verify_final>
s_application_result apply_reviewed_partition(const s_reconstruction_review& review,
    s_idb_range original, bool confirmed, t_revalidate revalidate, t_shrink shrink,
    t_unoccupied unoccupied, t_create create, t_verify verify, t_verify_final verify_final)
{
    using enum e_application_status;
    s_application_result result{};
    if (!confirmed || !review.reviewable() || review.ranges.size() < 2 ||
        review.ranges.size() > max_plan_candidates || original.end <= original.begin ||
        (original.begin & 3u) != 0 || (original.end & 3u) != 0)
    {
        return result;
    }
    auto next = original.begin;
    for (const auto& range : review.ranges)
    {
        if (range.begin != next || range.end <= range.begin ||
            range.end > original.end || (range.end & 3u) != 0)
        {
            return result;
        }
        next = range.end;
    }
    if (next != original.end)
    {
        return result;
    }
    if (!revalidate())
    {
        result.status = stale;
        return result;
    }
    const auto& retained = review.ranges.front();
    result.mutation_attempted = true;
    result.failed_range = retained;
    if (!shrink(retained))
    {
        result.status = shrink_failed;
        return result;
    }
    if (!verify(retained))
    {
        result.status = shrink_unverified;
        return result;
    }
    ++result.verified_ranges;
    for (std::size_t i = 1; i < review.ranges.size(); ++i)
    {
        const auto& range = review.ranges[i];
        result.failed_range = range;
        if (!unoccupied(range))
        {
            result.status = occupied;
            return result;
        }
        if (!create(range))
        {
            result.status = create_failed;
            return result;
        }
        if (!verify(range))
        {
            result.status = create_unverified;
            return result;
        }
        ++result.verified_ranges;
    }
    result.failed_range.reset();
    if (!verify_final(review.ranges))
    {
        result.status = final_unverified;
        return result;
    }
    result.status = complete;
    return result;
}
}
