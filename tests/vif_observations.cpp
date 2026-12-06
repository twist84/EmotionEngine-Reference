#include <ee_reference/vif_observations.hpp>

namespace d = ee_reference::devices;
using width = d::e_vif_v3_width;
using status = d::e_vif_v3_status;
using source = d::e_vif_v3_w_source;

constexpr std::array<std::uint8_t, 8> input{1, 0, 2, 0, 3, 0, 0x80, 0xff};
constexpr auto signed_v3 = d::observe_vif_v3(input, width::bits16, false, 1, 1);
static_assert(signed_v3.status == status::ready && signed_v3.xyz[2] == 3 &&
    signed_v3.runtime_w == 0u && signed_v3.peer_w == 0xffffff80u && signed_v3.consumed_bytes == 6);
static_assert(d::observe_vif_v3(input, width::bits16, true, 1, 1).peer_w == 0xff80u);
static_assert(d::observe_vif_v3(input, width::bits16, true, 2, 1).peer_w == 0u);
static_assert(d::observe_vif_v3(std::span(input).first(6), width::bits16, true, 1, 1).status ==
    status::missing_lookahead);
static_assert(d::observe_vif_v3(std::span(input).first(6), width::bits16, true, 2, 1).status ==
    status::ready);
static_assert(d::observe_vif_v3(std::span(input).first(5), width::bits16, true, 2, 1).status ==
    status::missing_xyz);
static_assert(!d::observe_peer_v3_w_source(width::bits8, 257, 1));
static_assert(!d::observe_peer_v3_w_source(width::bits32, 1, 5));

constexpr std::array<std::uint32_t, 4> row{1, 2, 3, 4}, column{10, 20, 30, 40};
static_assert(d::observe_vif_lane(0, 0, 0, false, false, 2, false, 0xffffffffu, row, column)
    ->updated_row == 0u);
static_assert(d::observe_vif_lane(1, 0, 0, false, false, 3, false, 8, row, column)
    ->updated_row == 8u);
static_assert(!d::observe_vif_lane(1, 0, 0, false, false, 3, true, 8, row, column)->updated_row);
static_assert(d::observe_vif_lane(1, 7, 0, false, true, 2, false, 8, row, column)->destination == 2u);
static_assert(d::observe_vif_lane(0, 7, 0x02000000u, true, false, 2, false, 8, row, column)
    ->destination == 40u);
static_assert(!d::observe_vif_lane(0, 7, 0x03000000u, true, false, 2, false, 8, row, column)
    ->destination);

int main()
{
    for (unsigned alignment = 0; alignment <= 4; ++alignment)
    {
        for (unsigned iteration = 0; iteration <= 256; ++iteration)
        {
            const bool zero16 = iteration % 2 == 0 &&
                ((iteration / 4 + 1 + (4 - alignment)) & 3u) == 0;
            if (d::observe_peer_v3_w_source(width::bits16, iteration, alignment) !=
                    (zero16 ? source::zero : source::following_element) ||
                d::observe_peer_v3_w_source(width::bits32, iteration, alignment) !=
                    (iteration == alignment ? source::following_element : source::zero) ||
                d::observe_peer_v3_w_source(width::bits8, iteration, alignment) !=
                    (iteration == alignment ? source::following_element : source::zero))
            {
                return 1;
            }
        }
    }
    // Independently express the padded V4-32, CL=WL=4 historical
    // STMOD input sequence; no original transcript is embedded.
    for (unsigned mode = 0; mode < 4; ++mode)
    {
        for (unsigned masked = 0; masked < 2; ++masked)
        {
            std::array<std::uint32_t, 4> current_row{0x1000u, 0x1000u, 0x1000u, 0x1000u};
            const auto expected_prior = [&](unsigned lane, unsigned cycle)
            {
                std::uint32_t result = 0x1000u;
                for (unsigned i = 0; i < cycle; ++i)
                {
                    if (masked != 0 && i == lane)
                    {
                        continue;
                    }
                    if (mode == 2)
                    {
                        result += i * 4u + lane;
                    }
                    else if (mode == 3)
                    {
                        result = i * 4u + lane;
                    }
                }
                return result;
            };
            for (unsigned cycle = 0; cycle < 4; ++cycle)
            {
                for (unsigned lane = 0; lane < 4; ++lane)
                {
                    const auto data = cycle * 4u + lane;
                    const auto prior = expected_prior(lane, cycle);
                    const auto expected = masked != 0 && cycle == lane ? prior :
                        mode == 1 || mode == 2 ? prior + data : data;
                    const auto observed = d::observe_vif_lane(lane, cycle, 0x40100401u,
                        masked != 0, false, mode, false, data, current_row, column);
                    if (!observed || !observed->destination || *observed->destination != expected)
                    {
                        return 2;
                    }
                    if (observed->updated_row)
                    {
                        current_row[lane] = *observed->updated_row;
                    }
                }
            }
            for (unsigned lane = 0; lane < 4; ++lane)
            {
                if (current_row[lane] != expected_prior(lane, 4))
                {
                    return 3;
                }
            }
        }
    }
    return 0;
}
