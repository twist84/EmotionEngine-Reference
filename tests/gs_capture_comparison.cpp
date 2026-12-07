#include <ee_reference/gs_capture_comparison.hpp>

#include <array>
#include <vector>

namespace d = ee_reference::devices;
using t_bytes = std::span<const std::uint8_t>;

int main()
{
    // Exhaustively compare three four-valued samples and four model
    // values, independent of any claimed physical capture provenance.
    for (unsigned a = 0u; a < 4u; ++a)
    {
        for (unsigned b = 0u; b < 4u; ++b)
        {
            for (unsigned c = 0u; c < 4u; ++c)
            {
                for (unsigned v = 0u; v < 4u; ++v)
                {
                    const std::array<std::uint8_t,4> first{0u,1u,2u,static_cast<std::uint8_t>(a)};
                    const std::array<std::uint8_t,4> second{0u,1u,2u,static_cast<std::uint8_t>(b)};
                    const std::array<std::uint8_t,4> third{0u,1u,2u,static_cast<std::uint8_t>(c)};
                    const std::array<std::uint8_t,4> model{0u,1u,2u,static_cast<std::uint8_t>(v)};
                    const std::array<t_bytes,3> captures{first,second,third};
                    const auto result = d::compare_gs_captures(model,captures);
                    const bool stable = a == b && a == c;
                    const bool match = v == a || v == b || v == c;
                    if (!result || result->words != 1u || result->samples != 3u ||
                        result->stable_match != static_cast<unsigned>(stable && match) ||
                        result->stable_difference != static_cast<unsigned>(stable && !match) ||
                        result->varying_observed_match != static_cast<unsigned>(!stable && match) ||
                        result->varying_unobserved != static_cast<unsigned>(!stable && !match) ||
                        result->first_sample_difference != static_cast<unsigned>(v != a))
                    {
                        return 1;
                    }
                }
            }
        }
    }
    std::vector<std::uint8_t> a(d::gs_vram_bytes),b(d::gs_vram_bytes),model(d::gs_vram_bytes);
    model[0] = 1u;                         // stable difference
    b[4] = 1u; model[4] = 1u;              // exact observed varying value
    b[8] = 2u; model[8] = 1u;              // between samples, never observed
    b.back() = 1u;                         // exact match to first sample
    const std::array<t_bytes,2> samples{a,b};
    const auto full = d::compare_gs_captures(model,samples);
    if (!full || full->words != 1048576u || full->stable_match != 1048572u ||
        full->stable_difference != 1u || full->varying_observed_match != 2u ||
        full->varying_unobserved != 1u || full->first_sample_difference != 3u)
    {
        return 2;
    }
    const std::array<t_bytes,2> reversed{b,a};
    const auto reordered = d::compare_gs_captures(model,reversed);
    if (!reordered || reordered->stable_match != full->stable_match ||
        reordered->stable_difference != full->stable_difference ||
        reordered->varying_observed_match != full->varying_observed_match ||
        reordered->varying_unobserved != full->varying_unobserved ||
        reordered->first_sample_difference != 3u)
    {
        return 3;
    }
    const std::array<t_bytes,65> too_many{};
    const std::array<t_bytes,2> short_sample{a,t_bytes{b}.first(4u)};
    const auto invalid = d::compare_gs_captures(t_bytes{model}.first(3u),samples);
    const auto single = d::compare_gs_captures(model,std::span(samples).first(1u));
    const auto many = d::compare_gs_captures(model,too_many);
    const auto unequal = d::compare_gs_captures(model,short_sample);
    const auto empty = d::compare_gs_captures({},samples);
    if (invalid || invalid.error() != d::e_gs_capture_error::invalid_extent ||
        single || single.error() != d::e_gs_capture_error::invalid_sample_count ||
        many || many.error() != d::e_gs_capture_error::invalid_sample_count ||
        unequal || unequal.error() != d::e_gs_capture_error::unequal_extent ||
        empty || empty.error() != d::e_gs_capture_error::invalid_extent)
    {
        return 4;
    }
    return 0;
}
