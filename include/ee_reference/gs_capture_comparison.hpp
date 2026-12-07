#pragma once

#include <ee_reference/gs_transfer.hpp>

#include <expected>

namespace ee_reference::devices
{
enum class e_gs_capture_error { invalid_extent, invalid_sample_count, unequal_extent };

struct s_gs_capture_comparison
{
    std::size_t words{}, samples{};
    std::size_t stable_match{}, stable_difference{};
    std::size_t varying_observed_match{}, varying_unobserved{};
    std::size_t first_sample_difference{};
};

// Compare raw four-byte storage words, not decoded RGBA pixels.
// Captures must describe the same extent and coordinate origin.
// Exact set membership is distinct from falling within a numeric range.
// No physical provenance, independence, repeatability or causal mechanism
// is inferred from these caller-supplied samples.
inline std::expected<s_gs_capture_comparison,e_gs_capture_error> compare_gs_captures(
    std::span<const std::uint8_t> candidate,
    std::span<const std::span<const std::uint8_t>> captures)
{
    if (candidate.empty() || candidate.size() > gs_vram_bytes ||
        candidate.size() % 4u != 0u)
    {
        return std::unexpected(e_gs_capture_error::invalid_extent);
    }
    if (captures.size() < 2u || captures.size() > 64u)
    {
        return std::unexpected(e_gs_capture_error::invalid_sample_count);
    }
    for (const auto capture : captures)
    {
        if (capture.size() != candidate.size())
        {
            return std::unexpected(e_gs_capture_error::unequal_extent);
        }
    }
    const auto word_at = [](std::span<const std::uint8_t> bytes,std::size_t offset)
    {
        return std::uint32_t{bytes[offset]} |
            (std::uint32_t{bytes[offset+1u]} << 8u) |
            (std::uint32_t{bytes[offset+2u]} << 16u) |
            (std::uint32_t{bytes[offset+3u]} << 24u);
    };
    s_gs_capture_comparison result{};
    result.words = candidate.size()/4u;
    result.samples = captures.size();
    for (std::size_t offset = 0u; offset < candidate.size(); offset += 4u)
    {
        const auto value = word_at(candidate,offset);
        const auto first = word_at(captures.front(),offset);
        bool varying = false, observed = value == first;
        if (!observed)
        {
            ++result.first_sample_difference;
        }
        for (const auto capture : captures.subspan(1u))
        {
            const auto sample = word_at(capture,offset);
            varying = varying || sample != first;
            observed = observed || sample == value;
        }
        if (varying)
        {
            if (observed)
            {
                ++result.varying_observed_match;
            }
            else
            {
                ++result.varying_unobserved;
            }
        }
        else if (observed)
        {
            ++result.stable_match;
        }
        else
        {
            ++result.stable_difference;
        }
    }
    return result;
}
}
