#include <ee_reference/vif_execution.hpp>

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
    // Independent source expansion oracle for all sixteen selectors.
    constexpr std::array<std::uint8_t,16> raw_bytes{
        0x81u,0x82u,0x83u,0x84u,0x85u,0x86u,0x87u,0x88u,
        0x89u,0x8au,0x8bu,0x8cu,0x8du,0x8eu,0x8fu,0x90u};
    using v3 = d::e_vif_v3_policy;
    for (unsigned selector = 0u; selector < 16u; ++selector)
    {
        const unsigned vl = selector % 4u;
        const unsigned lanes = selector / 4u + 1u;
        const bool valid = vl != 3u || selector == 15u;
        const unsigned count = selector == 15u ? 2u : valid ? lanes * (4u >> vl) : 0u;
        for (bool unsigned_value : {false,true})
        {
            const auto expanded = d::expand_vif_vector(selector,
                std::span(raw_bytes).first(count),unsigned_value,v3::zero_w);
            if (expanded.has_value() != valid)
            {
                return 4;
            }
            if (!valid)
            {
                continue;
            }
            if (selector == 15u)
            {
                if (*expanded != d::t_vif_vector{8u,160u,0u,128u})
                {
                    return 5;
                }
            }
            else
            {
                const unsigned width_bytes = 4u >> vl;
                for (unsigned lane = 0u; lane < 4u; ++lane)
                {
                    std::uint32_t expected = 0u;
                    if (lanes != 3u || lane != 3u)
                    {
                        const unsigned first = (lane % lanes) * width_bytes;
                        expected = !unsigned_value && width_bytes != 4u ? 0xffffffffu : 0u;
                        for (unsigned byte = width_bytes; byte > 0u; --byte)
                        {
                            expected = (expected << 8u) | raw_bytes[first+byte-1u];
                        }
                    }
                    if ((*expanded)[lane] != expected)
                    {
                        return 6;
                    }
                }
            }
        }
    }
    if (d::expand_vif_vector(10u,std::span(raw_bytes).first(3u),true) ||
        d::expand_vif_vector(12u,std::span(raw_bytes).first(15u),true))
    {
        return 7;
    }
    // All nonzero raw cycle pairs, with an independent count oracle
    // for both partial and complete cycles and NUM=0.
    d::s_vif_unpack_state unpack{};
    for (unsigned cl = 1u; cl <= 255u; ++cl)
    {
        for (unsigned wl = 1u; wl <= 255u; ++wl)
        {
            unpack.cycle = d::s_vif_cycle{cl,wl};
            const auto plan = d::plan_vif_unpack(0x62000000u,unpack,d::e_vif_unit::vif0);
            if (!plan || plan->steps.size() != 256u)
            {
                return 8;
            }
            unsigned expected_source = 0u;
            for (unsigned i = 0u; i < 256u; ++i)
            {
                const auto& step = plan->steps[i];
                const unsigned group = i / wl, within = i % wl;
                const unsigned expected_address = (group * (cl > wl ? cl : wl) + within) & 255u;
                const bool fill = wl > cl && within >= cl;
                if (step.destination != expected_address || step.cycle != within ||
                    step.source_vector.has_value() == fill ||
                    (!fill && *step.source_vector != expected_source++))
                {
                    return 9;
                }
            }
            if (plan->logical_bytes != expected_source ||
                plan->padded_bytes != (expected_source + 3u) / 4u * 4u)
            {
                return 10;
            }
        }
    }
    std::array<d::t_vif_vector,256> memory{};
    unpack.cycle = d::s_vif_cycle{2u,4u};
    unpack.row = {10u,20u,30u,40u};
    unpack.column = {100u,200u,300u,400u};
    unpack.mode = 2u;
    unpack.mask = 0x00e40000u; // cycle 2: data,row,col,protected
    memory[0][3] = 0xabcdef01u;
    constexpr std::array<std::uint8_t,4> fill_bytes{1u,2u,0xfeu,0xffu};
    if (!d::execute_vif_unpack(0x720400feu,fill_bytes,unpack,d::e_vif_unit::vif0,memory) ||
        memory[254] != d::t_vif_vector{11u,21u,31u,41u} ||
        memory[255] != d::t_vif_vector{13u,23u,33u,43u} ||
        memory[0] != d::t_vif_vector{13u,23u,300u,0xabcdef01u} ||
        memory[1] != unpack.row || unpack.row != d::t_vif_vector{13u,23u,33u,43u})
    {
        return 11;
    }
    const auto prior = memory;
    const auto prior_row = unpack.row;
    if (d::execute_vif_unpack(0xf20400feu,fill_bytes,unpack,d::e_vif_unit::vif0,memory) ||
        d::execute_vif_unpack(0x720400feu,std::span(fill_bytes).first(3u),unpack,d::e_vif_unit::vif0,memory) ||
        memory != prior || unpack.row != prior_row)
    {
        return 12;
    }
    unpack.cycle = d::s_vif_cycle{1u,1u};
    unpack.mode = 0u;
    std::array<d::t_vif_vector,1024> vu1{};
    unpack.tops = 1023u;
    if (!d::execute_vif_unpack(0x6a018001u,fill_bytes,unpack,d::e_vif_unit::vif1,vu1,v3::zero_w) ||
        vu1[0] != d::t_vif_vector{1u,2u,0xfffffffeu,0u} ||
        d::execute_vif_unpack(0x6a018001u,fill_bytes,unpack,d::e_vif_unit::vif1,vu1) ||
        d::plan_vif_unpack(0x62018001u,unpack,d::e_vif_unit::vif0))
    {
        return 13;
    }
    unpack.cycle = d::s_vif_cycle{0u,1u};
    if (d::plan_vif_unpack(0x62010000u,unpack,d::e_vif_unit::vif0))
    {
        return 14;
    }
    // A contiguous command sequence with exact command boundaries.
    // STCYCL, BASE, OFFSET, ITOP, STMOD, STROW, STCOL, STMASK,
    // MARK and a signed S-8 UNPACK with explicit word padding.
    std::vector<std::uint8_t> packet;
    const auto append = [&](std::uint32_t word)
    {
        for (unsigned byte = 0u; byte < 4u; ++byte)
        {
            packet.push_back(static_cast<std::uint8_t>(word >> (8u * byte)));
        }
    };
    for (auto word : {0x01000101u,0x030003ffu,0x02000002u,0x040003feu,
        0x05000002u,0x30000000u,10u,20u,30u,40u,0x31000000u,
        100u,200u,300u,400u,0x20000000u,0u,0x07001234u,
        0x62018001u,0xffff0080u})
    {
        append(word);
    }
    d::s_vif_packet_state context{};
    std::array<d::t_vif_micro_pair,2048> micro{};
    std::size_t cursor = 0u;
    unsigned commands = 0u;
    for (; cursor < packet.size(); ++commands)
    {
        const auto retired = d::retire_vif_packet(packet,cursor,context,
            d::e_vif_unit::vif1,vu1,micro);
        if (!retired || retired->next_offset <= cursor)
        {
            return 15;
        }
        cursor = retired->next_offset;
    }
    if (commands != 10u || cursor != packet.size() || context.base != 1023u ||
        context.offset != 2u || context.itops != 1022u || context.dbf ||
        context.unpack.tops != 1023u || !context.mark_pending ||
        context.mark != 0x1234u || vu1[0] != d::t_vif_vector{
            0xffffff8au,0xffffff94u,0xffffff9eu,0xffffffa8u} ||
        context.unpack.row != vu1[0])
    {
        return 16;
    }
    if (!d::acknowledge_vif1_start(context) || !context.dbf ||
        context.top != 1023u || context.itop != 1022u ||
        context.unpack.tops != 1u || !d::acknowledge_vif1_start(context) ||
        context.dbf || context.top != 1u || context.unpack.tops != 1023u)
    {
        return 17;
    }
    packet.clear();
    for (auto word : {0x4a0207ffu,0x12345678u,0x87654321u,
        0xaabbccddu,0x01020304u,0x14000001u})
    {
        append(word);
    }
    const auto mpg = d::retire_vif_packet(packet,0u,context,d::e_vif_unit::vif1,vu1,micro);
    if (!mpg || mpg->uploaded_pairs != 2u || mpg->next_offset != 20u ||
        micro[2047] != d::t_vif_micro_pair{0x12345678u,0x87654321u} ||
        micro[0] != d::t_vif_micro_pair{0xaabbccddu,0x01020304u})
    {
        return 18;
    }
    const auto external = d::retire_vif_packet(packet,20u,context,d::e_vif_unit::vif1,vu1,micro);
    const auto before_micro = micro;
    const auto short_mpg = d::retire_vif_packet(std::span(packet).first(19u),
        0u,context,d::e_vif_unit::vif1,vu1,micro);
    if (external || external.error() != d::e_vif_packet_error::external_boundary ||
        short_mpg || short_mpg.error() != d::e_vif_packet_error::framing ||
        micro != before_micro || context.unpack.tops != 1023u)
    {
        return 19;
    }
    std::array<d::t_vif_micro_pair,512> micro0{};
    d::s_vif_packet_state context0{};
    const auto mpg0 = d::retire_vif_packet(packet,0u,context0,d::e_vif_unit::vif0,memory,micro0);
    if (!mpg0 || micro0[511] != micro[2047] || micro0[0] != micro[0])
    {
        return 20;
    }
    packet.clear();
    append(0x03000001u);
    const auto base0 = d::retire_vif_packet(packet,0u,context0,d::e_vif_unit::vif0,memory,micro0);
    if (base0 || base0.error() != d::e_vif_packet_error::unsupported_command || context0.base != 0u)
    {
        return 21;
    }
    packet.clear();
    append(0x85000003u);
    const auto irq = d::retire_vif_packet(packet,0u,context0,d::e_vif_unit::vif0,memory,micro0);
    if (irq || irq.error() != d::e_vif_packet_error::irq_requires_context || context0.unpack.mode != 0u)
    {
        return 22;
    }
    return 0;
}
