#pragma once

#include <ee_reference/erx.hpp>

#include <set>

namespace ee_reference::elf
{
enum class e_erx_version_policy { ignore, exact_low16, exact_raw };
enum class e_erx_policy_status
{
    no_matching_record, ambiguous_records, incomplete_record,
    missing_ordinal, zero_word, unique_nonzero_word
};

struct s_erx_policy_candidate
{
    bool active, version_matches;
};

struct s_erx_policy_observation
{
    s_erx_binding_observation binding;
    e_erx_version_policy version_policy;
    std::vector<s_erx_policy_candidate> policy_candidates;
    e_erx_policy_status status;
    std::optional<std::size_t> unique_candidate;
    std::size_t matching_records = 0;
};

// The caller supplies the active provider identities and the version
// comparison policy. These are not Sony loader compatibility rules.
// Do not choose by order, nonzero words, highest version or a complete
// record when another matching active record is incomplete. Preserve
// all name matches, even excluded or duplicated records. Only report
// a unique raw word when exactly one record survives the explicit
// policy and the record is complete with a nonzero ordinal word.
inline std::optional<s_erx_policy_observation> observe_erx_provider_policy(
    const s_erx_record_header& stub, std::string_view name,
    const s_erx_addressed_slot& slot, std::span<const s_erx_export_view> providers,
    std::span<const std::uint64_t> active_providers, e_erx_version_policy policy,
    std::size_t max_providers = 4096)
{
    if (active_providers.size() > max_providers ||
        (policy != e_erx_version_policy::ignore &&
         policy != e_erx_version_policy::exact_low16 &&
         policy != e_erx_version_policy::exact_raw))
    {
        return {};
    }
    const std::set<std::uint64_t> active(active_providers.begin(), active_providers.end());
    if (active.size() != active_providers.size())
    {
        return {};
    }
    auto binding = observe_erx_binding_candidates(stub, name, slot, providers, max_providers);
    if (!binding)
    {
        return {};
    }
    s_erx_policy_observation result{std::move(*binding), policy, {},
        e_erx_policy_status::no_matching_record, {}, 0};
    std::optional<std::size_t> index;
    for (std::size_t i = 0; i < result.binding.candidates.size(); ++i)
    {
        const auto& candidate = result.binding.candidates[i];
        const bool is_active = active.contains(candidate.provider);
        const bool version_matches = policy == e_erx_version_policy::ignore ||
            (policy == e_erx_version_policy::exact_low16 && candidate.low_version_equal) ||
            (policy == e_erx_version_policy::exact_raw &&
             candidate.version_raw == result.binding.import_version_raw);
        result.policy_candidates.push_back({is_active, version_matches});
        if (is_active && version_matches)
        {
            ++result.matching_records;
            index = i;
        }
    }
    if (result.matching_records > 1u)
    {
        result.status = e_erx_policy_status::ambiguous_records;
    }
    else if (index)
    {
        const auto& candidate = result.binding.candidates[*index];
        if (candidate.status == e_erx_binding_status::incomplete_record)
        {
            result.status = e_erx_policy_status::incomplete_record;
        }
        else if (!candidate.raw_word)
        {
            result.status = e_erx_policy_status::missing_ordinal;
        }
        else if (*candidate.raw_word == 0)
        {
            result.status = e_erx_policy_status::zero_word;
        }
        else
        {
            result.status = e_erx_policy_status::unique_nonzero_word;
            result.unique_candidate = index;
        }
    }
    return result;
}
}
