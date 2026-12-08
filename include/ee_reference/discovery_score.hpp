#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <map>
#include <optional>
#include <span>
#include <utility>

namespace ee_reference::analysis
{
// Ground truth is supplied externally; an address alone is not an image key.
struct s_discovery_entry
{
    std::uint64_t image;
    std::uint32_t address;
};

struct s_discovery_score
{
    std::size_t truth_unique, reported_unique, matched, missing, extra;
    std::size_t truth_duplicates, reported_duplicates;
    std::optional<double> precision() const
    {
        return reported_unique ? std::optional<double>{
            static_cast<double>(matched)/static_cast<double>(reported_unique)} : std::nullopt;
    }
    std::optional<double> recall() const
    {
        return truth_unique ? std::optional<double>{
            static_cast<double>(matched)/static_cast<double>(truth_unique)} : std::nullopt;
    }
};

enum class e_discovery_score_error { work_limit, unaligned_entry };

// Scores starts only, not extents or alternate-entry completeness.
// Duplicates are reported and do not inflate either denominator.
inline std::expected<s_discovery_score,e_discovery_score_error> score_discovery_starts(
    std::span<const s_discovery_entry> truth,
    std::span<const s_discovery_entry> reported,
    std::size_t limit=1000000u)
{
    using e = e_discovery_score_error;
    if (truth.size()>limit || reported.size()>limit-truth.size() ||
        truth.size()>1000000u || reported.size()>1000000u-truth.size())
    {
        return std::unexpected(e::work_limit);
    }
    std::map<std::pair<std::uint64_t,std::uint32_t>,unsigned> entries;
    s_discovery_score result{};
    for (const auto& entry:truth)
    {
        if (entry.address%4u)
        {
            return std::unexpected(e::unaligned_entry);
        }
        auto& flags=entries[{entry.image,entry.address}];
        if (flags&1u)
        {
            ++result.truth_duplicates;
        }
        else
        {
            ++result.truth_unique;
            flags|=1u;
        }
    }
    for (const auto& entry:reported)
    {
        if (entry.address%4u)
        {
            return std::unexpected(e::unaligned_entry);
        }
        auto& flags=entries[{entry.image,entry.address}];
        if (flags&2u)
        {
            ++result.reported_duplicates;
        }
        else
        {
            ++result.reported_unique;
            result.matched+=(flags&1u)?1u:0u;
            flags|=2u;
        }
    }
    result.missing=result.truth_unique-result.matched;
    result.extra=result.reported_unique-result.matched;
    return result;
}
}
