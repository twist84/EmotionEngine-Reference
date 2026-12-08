#include <ee_reference/vif_transport.hpp>

#include <cstdint>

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
    // Compare an immutable input with a byte span into the destination itself.
    // Include the original two-pair overlap, wrap and NUM=0 (256 pairs).
    for (const unsigned count : {2u,256u})
    {
        for (const unsigned start : {1u,511u})
        {
            packet.clear();
            append(0x4a000000u | ((count & 255u) << 16u) | start);
            for (unsigned i = 0u; i < count; ++i)
            {
                append(0x11110000u + i);
                append(0x22220000u + i);
            }
            std::array<d::t_vif_micro_pair,512> aliased{};
            auto* raw = reinterpret_cast<std::uint8_t*>(aliased.data());
            std::copy(packet.begin(),packet.end(),raw);
            auto separate = aliased;
            d::s_vif_packet_state alias_state{}, separate_state{};
            const auto aliased_packet = std::span<const std::uint8_t>(raw,packet.size());
            const auto snapshot = aliased;
            const auto truncated = d::retire_vif_packet(aliased_packet.first(aliased_packet.size() - 1u),
                0u,alias_state,d::e_vif_unit::vif0,memory,aliased);
            const auto expected = d::retire_vif_packet(packet,0u,separate_state,
                d::e_vif_unit::vif0,memory,separate);
            if (truncated || truncated.error() != d::e_vif_packet_error::framing ||
                aliased != snapshot || !expected)
            {
                return 38;
            }
            const auto actual = d::retire_vif_packet(aliased_packet,0u,alias_state,
                d::e_vif_unit::vif0,memory,aliased);
            if (!actual || actual->uploaded_pairs != count ||
                actual->next_offset != packet.size() || aliased != separate ||
                aliased[(start + count - 1u) % 512u] !=
                    d::t_vif_micro_pair{0x11110000u + count - 1u,0x22220000u + count - 1u})
            {
                return 39;
            }
        }
    }
    // STROW/STCOL use the same complete-payload snapshot contract as MPG.
    const d::t_vif_vector fixed_values{0x11111111u,0x22222222u,0x33333333u,0x44444444u};
    const auto before_data = memory;
    const auto before_code = micro0;
    for (const auto command : {0x30000000u,0x31000000u})
    {
        packet.clear();
        append(command);
        for (const auto value : fixed_values)
        {
            append(value);
        }
        d::s_vif_packet_state separate_state{};
        const auto separate = d::retire_vif_packet(packet,0u,separate_state,
            d::e_vif_unit::vif0,memory,micro0);
        const auto& values = command == 0x30000000u ? separate_state.unpack.row :
            separate_state.unpack.column;
        if (!separate || separate->next_offset != 20u || separate->uploaded_pairs != 0u ||
            values != fixed_values)
        {
            return 40;
        }
    }
    // Put the STCOL command and its first word in the preceding ROW storage.
    // The remaining three source words overlap COL[0..2].
    d::s_vif_packet_state alias_state{};
    auto* raw_state = reinterpret_cast<std::uint8_t*>(&alias_state);
    const auto col_offset = reinterpret_cast<std::uintptr_t>(alias_state.unpack.column.data()) -
        reinterpret_cast<std::uintptr_t>(&alias_state);
    const auto row_offset = reinterpret_cast<std::uintptr_t>(alias_state.unpack.row.data()) -
        reinterpret_cast<std::uintptr_t>(&alias_state);
    if (col_offset < row_offset + 8u || col_offset + 12u > sizeof(alias_state) ||
        col_offset - row_offset != sizeof(d::t_vif_vector))
    {
        return 41;
    }
    const auto input_offset = static_cast<std::size_t>(col_offset - 8u);
    std::copy(packet.begin(),packet.end(),raw_state + input_offset);
    const auto alias_input = std::span<const std::uint8_t>(raw_state + input_offset,packet.size());
    const auto before_row = alias_state.unpack.row;
    const auto before_column = alias_state.unpack.column;
    const auto short_col = d::retire_vif_packet(alias_input.first(19u),0u,alias_state,
        d::e_vif_unit::vif0,memory,micro0);
    if (short_col || short_col.error() != d::e_vif_packet_error::framing ||
        alias_state.unpack.row != before_row || alias_state.unpack.column != before_column)
    {
        return 42;
    }
    const auto actual_col = d::retire_vif_packet(alias_input,0u,alias_state,
        d::e_vif_unit::vif0,memory,micro0);
    if (!actual_col || actual_col->next_offset != 20u || actual_col->uploaded_pairs != 0u ||
        alias_state.unpack.column != fixed_values || alias_state.unpack.row != before_row ||
        memory != before_data || micro0 != before_code)
    {
        return 43;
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
    // Fragments can split either the command word or its data.
    // Compare each possible byte split with a fixed expected outcome.
    packet.clear();
    for (auto word : {0x01000101u,0x30000000u,1u,2u,3u,4u,
        0x05000002u,0x62010001u,0xffffff80u,0x070055aau})
    {
        append(word);
    }
    for (std::size_t split = 0u; split <= packet.size(); ++split)
    {
        d::c_vif_transport transport(d::e_vif_unit::vif0,packet.size());
        d::s_vif_packet_state state{};
        std::array<d::t_vif_vector,256> scratch{};
        std::array<d::t_vif_micro_pair,512> code_memory{};
        if (!transport.append(std::span(packet).first(split)))
        {
            return 23;
        }
        unsigned retired_count = 0u;
        for (unsigned part = 0u; part < 2u; ++part)
        {
            for (; transport.front(state); ++retired_count)
            {
                if (!transport.retire_local(state,scratch,code_memory))
                {
                    return 24;
                }
            }
            const auto offset_before = transport.stream_offset();
            const auto pending_before = transport.pending_bytes().size();
            if (transport.retire_local(state,scratch,code_memory) ||
                transport.stream_offset() != offset_before ||
                transport.pending_bytes().size() != pending_before)
            {
                return 25;
            }
            if (part == 0u && !transport.append(std::span(packet).subspan(split)))
            {
                return 26;
            }
        }
        if (retired_count != 5u || transport.stream_offset() != packet.size() ||
            !transport.pending_bytes().empty() || state.mark != 0x55aau ||
            scratch[1] != d::t_vif_vector{0xffffff81u,0xffffff82u,0xffffff83u,0xffffff84u} ||
            state.unpack.row != scratch[1])
        {
            return 27;
        }
    }
    packet.clear();
    for (auto word : {0x50000001u,0xdeadbeefu,0x11223344u,0x55667788u,
        0xaabbccddu,0x05000003u,0x50000001u,1u,2u,3u,4u})
    {
        append(word);
    }
    d::c_vif_transport transport(d::e_vif_unit::vif1,packet.size());
    d::s_vif_packet_state state{};
    using disposition = d::e_vif_external_disposition;
    if (!transport.append(std::span(packet).first(19u)) || transport.front(state) ||
        !transport.append(std::span(packet).subspan(19u)) ||
        transport.append(std::span(packet).first(1u)))
    {
        return 28;
    }
    const auto direct = transport.front(state);
    if (!direct || direct->bytes != 20u || direct->raw != 0x50000001u ||
        direct->stream_offset != 0u ||
        transport.retire_local(state,vu1,micro) || transport.stream_offset() != 0u)
    {
        return 29;
    }
    const auto forged = d::s_vif_transport_frame{1u,direct->raw,direct->bytes};
    if (transport.settle_external(forged,state,disposition::accepted) ||
        !transport.settle_external(*direct,state,disposition::pending) ||
        !transport.settle_external(*direct,state,disposition::rejected) ||
        !transport.settle_external(*direct,state,disposition::cancelled) ||
        transport.pending_bytes().size() != packet.size())
    {
        return 30;
    }
    if (!transport.settle_external(*direct,state,disposition::accepted) ||
        transport.stream_offset() != 20u ||
        transport.settle_external(*direct,state,disposition::accepted) ||
        !transport.retire_local(state,vu1,micro) || state.unpack.mode != 3u)
    {
        return 31;
    }
    const auto next_direct = transport.front(state);
    if (!next_direct || next_direct->stream_offset != 24u ||
        next_direct->raw != direct->raw ||
        transport.settle_external(*direct,state,disposition::accepted))
    {
        return 32;
    }
    transport.discard_pending();
    if (transport.stream_offset() != packet.size() ||
        !transport.pending_bytes().empty() ||
        !transport.append(std::span(packet).first(20u)) ||
        transport.settle_external(*next_direct,state,disposition::accepted))
    {
        return 33;
    }
    d::c_vif_transport transport0(d::e_vif_unit::vif0);
    if (!transport0.append(std::span(packet).first(20u)))
    {
        return 34;
    }
    const auto unsupported = transport0.front(state);
    if (!unsupported || transport0.settle_external(*unsupported,state,disposition::accepted))
    {
        return 35;
    }
    packet.clear();
    append(0x94000000u); // IRQ-marked MSCAL
    transport.discard_pending();
    if (!transport.append(packet))
    {
        return 36;
    }
    const auto irq_frame = transport.front(state);
    if (!irq_frame || transport.settle_external(*irq_frame,state,disposition::accepted))
    {
        return 37;
    }
    return 0;
}
