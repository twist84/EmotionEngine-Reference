#include <ee_reference/runtime_observations.hpp>

#include <array>
#include <limits>

namespace d = ee_reference::devices;

int main()
{
    for (unsigned qwc = 0; qwc <= 8u; ++qwc)
    {
        for (unsigned words = 0; words <= 35u; ++words)
        {
            for (unsigned mapped = 0; mapped <= 8u; ++mapped)
            {
                for (bool permitted : {false,true})
                {
                    unsigned expected = 0;
                    for (; permitted && expected < qwc && expected < mapped &&
                        (expected + 1u) * 4u <= words; ++expected)
                    {
                    }
                    const auto progress = d::observe_qword_progress(qwc,words,mapped,permitted);
                    if (progress.moved_qwc != expected || progress.remaining_qwc != qwc - expected ||
                        progress.remaining_fifo_words != words - expected * 4u)
                    {
                        return 1;
                    }
                }
            }
        }
    }
    constexpr auto max = std::numeric_limits<std::uint32_t>::max();
    constexpr auto large = d::observe_qword_progress(max,max,max,true);
    static_assert(large.moved_qwc == max / 4u && large.remaining_fifo_words == 3u);
    using e = d::e_order_violation;
    // H6-D1: A < C < B, but A and B compare equivalent.
    constexpr std::array<std::uint8_t,9> witness{0,0,1,0,0,0,0,1,0};
    constexpr auto bad = d::audit_strict_weak_order(witness,3u);
    static_assert(bad && bad->violation != e::none);
    constexpr std::array<std::uint8_t,9> repaired{0,1,1,0,0,0,0,1,0};
    static_assert(d::audit_strict_weak_order(repaired,3u)->violation == e::none);
    constexpr std::array<std::uint8_t,9> equivalence_failure{0,0,1,0,0,0,0,0,0};
    static_assert(d::audit_strict_weak_order(equivalence_failure,3u)->violation == e::equivalence_transitivity);
    unsigned valid = 0;
    for (unsigned mask = 0; mask < 512u; ++mask)
    {
        std::array<std::uint8_t,9> relation{};
        for (unsigned i = 0; i < relation.size(); ++i)
        {
            relation[i] = static_cast<std::uint8_t>((mask >> i) & 1u);
        }
        const auto result = d::audit_strict_weak_order(relation,3u);
        if (!result)
        {
            return 2;
        }
        // Independent oracle: every weak ordering of three elements can
        // be represented by three integer ranks, with ties allowed.
        bool expected = false;
        for (unsigned a = 0; a < 3u; ++a)
        {
            for (unsigned b = 0; b < 3u; ++b)
            {
                for (unsigned c = 0; c < 3u; ++c)
                {
                    const std::array ranks{a,b,c};
                    bool matches = true;
                    for (unsigned i = 0; i < 3u; ++i)
                    {
                        for (unsigned j = 0; j < 3u; ++j)
                        {
                            matches = matches && ((relation[i * 3u + j] != 0u) == (ranks[i] < ranks[j]));
                        }
                    }
                    expected = expected || matches;
                }
            }
        }
        if ((result->violation == e::none) != expected)
        {
            return 3;
        }
        valid += expected ? 1u : 0u;
    }
    constexpr std::array<std::uint8_t,1> malformed{2u};
    constexpr std::array<std::uint8_t,4096> boundary{};
    if (valid != 13u || d::audit_strict_weak_order(malformed,1u) ||
        d::audit_strict_weak_order(witness,2u) || d::audit_strict_weak_order({},65u) ||
        d::audit_strict_weak_order({},0u)->violation != e::none ||
        d::audit_strict_weak_order(boundary,64u)->violation != e::none)
    {
        return 4;
    }
    return 0;
}
