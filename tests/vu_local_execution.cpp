#include <ee_reference/vu_local_execution.hpp>

namespace ee = ee_reference;

int main()
{
    using op = ee::e_vu_memory_op;
    ee::s_vu_register_file regs{};
    std::array<ee::s_vu_vector, 256> memory{};
    constexpr ee::s_vu_vector words{0x12345678u, 0x89abcdefu, 0xffff0001u, 0x80000000u};
    constexpr ee::s_vu_vector previous{1, 2, 3, 4};
    memory[3] = words;
    for (unsigned mask = 0; mask < 16; ++mask)
    {
        regs.vi[1] = 4;
        regs.vf[2] = previous;
        const auto load = ee::execute_vu_local_memory(regs, memory, false, op::lqd, 1, 2, mask);
        if (!load || load->qword != 3 || load->byte_offset != 48 || load->latency != 4 ||
            regs.vi[1] != 3 || regs.vf[2] != ee::specified_vu_vector_write(previous, words, mask, 2))
        {
            return 1;
        }
        regs.vf[2] = previous;
        const auto conflict = ee::execute_vu_local_memory(regs, memory, false, op::lqi, 1, 2, mask, 0, 2);
        if (!conflict || !conflict->vf_discarded || regs.vi[1] != 4 || regs.vf[2] != previous)
        {
            return 2;
        }
        regs.vi[2] = 0xabcd;
        memory[4] = previous;
        const auto store = ee::execute_vu_local_memory(regs, memory, false, op::isw, 1, 2, mask);
        if (!store || memory[4] != ee::specified_vu_vector_write(previous,
            {0xabcdu, 0xabcdu, 0xabcdu, 0xabcdu}, mask, 1))
        {
            return 3;
        }
        const auto integer = ee::execute_vu_local_memory(regs, memory, false, op::ilw, 1, 3, mask, -1);
        if (integer.has_value() != (std::popcount(mask) == 1))
        {
            return 4;
        }
        if (integer)
        {
            for (unsigned lane = 0; lane < 4; ++lane)
            {
                if ((mask & (8u >> lane)) != 0 && regs.vi[3] != (words[lane] & 0xffffu))
                {
                    return 5;
                }
            }
        }
    }
    regs.vi[1] = 3;
    regs.vf[2] = words;
    const auto sq = ee::execute_vu_local_memory(regs, memory, false, op::sqi, 1, 2, 15);
    if (!sq || regs.vi[1] != 4 || memory[3] != words)
    {
        return 6;
    }
    const auto sqd = ee::execute_vu_local_memory(regs, memory, false, op::sqd, 1, 0, 15);
    if (!sqd || regs.vi[1] != 3 || memory[3] != ee::specified_vf0)
    {
        return 7;
    }
    regs.vi[0] = 99;
    const auto zero = ee::execute_vu_local_memory(regs, memory, false, op::lqd, 0, 0, 15);
    if (!zero || zero->qword != 0 || !zero->vf_discarded || regs.read_vi(0) != 0)
    {
        return 8;
    }
    regs.vi[1] = 256;
    const auto outside = ee::execute_vu_local_memory(regs, memory, false, op::sqi, 1, 2, 15);
    if (outside || regs.vi[1] != 256 ||
        ee::execute_vu_local_memory(regs, memory, false, op::lq, 1, 2, 15, -1, {}, true) ||
        ee::execute_vu_local_memory(regs, memory, true, op::lq, 1, 2, 15))
    {
        return 9;
    }
    using branch = ee::e_vu_branch_op;
    // Historical VU0 JALR source/return register alias fixture.
    for (unsigned link : {1u, 2u})
    {
        regs.vi[1] = 6;
        const auto jump = ee::execute_vu_local_branch(regs, false, branch::jalr, 16, 1, link);
        if (!jump || jump->next_pc != 48 || jump->delay_pc != 24 || jump->link != 4 ||
            regs.vi[link] != 4)
        {
            return 10;
        }
    }
    for (unsigned bits = 0; bits <= 65535u; ++bits)
    {
        regs.vi[1] = static_cast<std::uint16_t>(bits);
        const bool negative = bits >= 32768;
        for (const auto kind : {branch::ibgez, branch::ibgtz, branch::iblez, branch::ibltz})
        {
            const bool take = kind == branch::ibgez ? !negative :
                kind == branch::ibgtz ? !negative && bits != 0 :
                kind == branch::iblez ? negative || bits == 0 : negative;
            const auto result = ee::execute_vu_local_branch(regs, false, kind, 32, 1, 0, -3);
            if (!result || result->taken != take || result->delay_pc != 40 ||
                result->next_pc != (take ? 16u : 48u))
            {
                return 11;
            }
        }
    }
    const auto bal = ee::execute_vu_local_branch(regs, false, branch::bal, 16, 0, 2, 3);
    if (!bal || bal->next_pc != 48 || regs.vi[2] != 4 ||
        ee::execute_vu_local_branch(regs, false, branch::b, 16, 0, 0, -100) ||
        ee::execute_vu_local_branch(regs, false, branch::b, 16, 0, 0, 0, true))
    {
        return 12;
    }

    using qop = ee::e_vu_q_lower;
    ee::s_vu_pair_clock clock{};
    ee::s_vu_pair_dependencies producer{};
    producer.upper_writes[2] = 8;
    producer.lower_writes[2] = 1;
    producer.lower_reads[2] = 8; // same-pair read does not interlock
    producer.vi_load_writes = 1u << 4u;
    const auto issued = ee::issue_vu_pair_clock(clock, producer, qop::div,
        0x40800000u, 0x40000000u, {}, false, true);
    if (!issued || issued->stall != 0 || issued->lower_discarded[2] != 1 ||
        clock.vf_remaining[2][0] != 3 || clock.vf_remaining[2][3] != 0 ||
        clock.vi_remaining[4] != 3 || clock.external.q.remaining != 6)
    {
        return 13;
    }
    ee::s_vu_pair_dependencies disjoint{};
    disjoint.upper_reads[2] = 1;
    const auto disjoint_issue = ee::issue_vu_pair_clock(clock, disjoint, qop::other, 0, 0, {}, false, true);
    if (!disjoint_issue || disjoint_issue->stall != 0 || clock.vf_remaining[2][0] != 2)
    {
        return 14;
    }
    ee::s_vu_pair_dependencies consumer{};
    consumer.lower_reads[2] = 8;
    consumer.vi_reads = 1u << 4u;
    const auto waited = ee::issue_vu_pair_clock(clock, consumer, qop::waitq, 0, 0, {}, false, true);
    if (!waited || waited->stall != 5 || waited->q != 0x40000000u ||
        clock.vf_remaining[2][0] != 0 || clock.vi_remaining[4] != 0)
    {
        return 15;
    }
    ee::s_vu_pair_dependencies zeros{};
    zeros.upper_writes[0] = 15;
    zeros.lower_reads[0] = 15;
    zeros.vi_reads = 1;
    zeros.vi_load_writes = 1;
    const auto zero_issue = ee::issue_vu_pair_clock(clock, zeros, qop::other, 0, 0, {}, false, true);
    if (!zero_issue || zero_issue->stall != 0 || clock.vf_remaining[0][0] != 0 ||
        clock.vi_remaining[0] != 0)
    {
        return 16;
    }
    zeros.upper_reads[1] = 16;
    if (ee::issue_vu_pair_clock(clock, zeros, qop::other, 0, 0, {}, false, true))
    {
        return 17;
    }
    // Independent VF and VI RAW delays, without any external stall.
    ee::s_vu_pair_clock raw_clock{};
    const auto raw_producer = ee::issue_vu_pair_clock(raw_clock, producer, qop::other, 0, 0, {}, false, false);
    const auto raw_consumer = ee::issue_vu_pair_clock(raw_clock, consumer, qop::other, 0, 0, {}, false, false);
    if (!raw_producer || !raw_consumer || raw_consumer->stall != 3 ||
        raw_clock.vf_remaining[2][0] != 0 || raw_clock.vi_remaining[4] != 0)
    {
        return 18;
    }

    // Test actual encoded register fields, not only explicit effects.
    constexpr std::uint32_t addx = 0x00000000u | (8u << 21u) | (3u << 16u) |
        (2u << 11u) | (1u << 6u);
    constexpr std::uint32_t move = 0x8000033cu | (1u << 21u) | (1u << 16u) | (4u << 11u);
    const auto decoded = ee::project_vu_pair_dependencies(move, addx, ee::e_vu_unit::vu1);
    if (!decoded || decoded->ordinary.upper_reads[2] != 8 ||
        decoded->ordinary.upper_reads[3] != 8 || decoded->ordinary.upper_writes[1] != 8 ||
        decoded->ordinary.lower_reads[4] != 1 || decoded->ordinary.lower_writes[1] != 1)
    {
        return 19;
    }
    const auto literal = ee::project_vu_pair_dependencies(move, addx | 0x80000000u, ee::e_vu_unit::vu0);
    if (!literal || !literal->writes_i || literal->ordinary.lower_reads[4] != 0)
    {
        return 20;
    }
    constexpr std::uint32_t ilw = 0x08000000u | (4u << 21u) | (5u << 16u) | (3u << 11u);
    const auto load_effect = ee::project_vu_pair_dependencies(ilw, addx, ee::e_vu_unit::vu0);
    if (!load_effect || load_effect->ordinary.vi_reads != (1u << 3u) ||
        load_effect->ordinary.vi_load_writes != (1u << 5u) ||
        load_effect->vi_writes != (1u << 5u) ||
        ee::project_vu_pair_dependencies(ilw | (1u << 15u), addx, ee::e_vu_unit::vu0))
    {
        return 21;
    }
    constexpr std::uint32_t eatanxy = 0x8180077cu | (6u << 11u);
    const auto efu_effect = ee::project_vu_pair_dependencies(eatanxy, addx, ee::e_vu_unit::vu1);
    if (!efu_effect || efu_effect->ordinary.lower_reads[6] != 12 ||
        ee::project_vu_pair_dependencies(eatanxy, addx, ee::e_vu_unit::vu0) ||
        ee::project_vu_pair_dependencies(ilw, addx, ee::e_vu_unit::vu1, true))
    {
        return 22;
    }
    ee::s_vu_control_cursor cursor{16, {}, false, false};
    if (!ee::retire_vu_control_pair(cursor, false, bal) || cursor.pc != 24 ||
        cursor.after_delay != 48u ||
        ee::retire_vu_control_pair(cursor, false, bal) ||
        !ee::retire_vu_control_pair(cursor, false) || cursor.pc != 48 ||
        cursor.after_delay ||
        !ee::retire_vu_control_pair(cursor, false, {}, true) || cursor.pc != 56 ||
        !cursor.end_pending || !ee::retire_vu_control_pair(cursor, false) ||
        !cursor.stopped || cursor.pc != 64 ||
        ee::retire_vu_control_pair(cursor, false))
    {
        return 23;
    }

    ee::s_vu_timed_state timed{};
    timed.registers.vf[2] = previous;
    ee::s_vu_decoded_dependencies produce{};
    produce.ordinary.upper_writes[2] = 8;
    produce.ordinary.lower_writes[2] = 1;
    produce.vi_writes = 1u << 3u;
    produce.ordinary.vi_load_writes = 1u << 3u;
    const auto produced = ee::issue_vu_timed_values(timed, produce, qop::other, {}, false, true,
        [&](const ee::s_vu_register_file&, std::uint32_t, std::uint32_t)
            -> std::optional<ee::s_vu_pair_values>
        {
            return ee::s_vu_pair_values{ee::s_vu_vf_value{2,8,words},
                ee::s_vu_vf_value{2,1,words}, ee::s_vu_vi_value{3,7}};
        });
    if (!produced || timed.registers.vf[2] != previous || timed.registers.vi[3] != 0)
    {
        return 24;
    }
    ee::s_vu_decoded_dependencies unresolved{};
    unresolved.vi_writes = 1u << 3u;
    if (ee::issue_vu_timed_values(timed, unresolved, qop::other, {}, false, true,
        [](const ee::s_vu_register_file&, std::uint32_t, std::uint32_t)
            -> std::optional<ee::s_vu_pair_values>
        {
            ee::s_vu_pair_values values{};
            values.vi = ee::s_vu_vi_value{3,9};
            return values;
        }) || timed.clock.vi_remaining[3] != 3)
    {
        return 29;
    }
    ee::s_vu_decoded_dependencies consume{};
    consume.ordinary.lower_reads[2] = 8;
    consume.ordinary.vi_reads = 1u << 3u;
    const auto consumed = ee::issue_vu_timed_values(timed, consume, qop::div, {}, false, true,
        [&](const ee::s_vu_register_file& snapshot, std::uint32_t, std::uint32_t)
            -> std::optional<ee::s_vu_pair_values>
        {
            if (snapshot.read_vf(2)[0] != words[0] || snapshot.read_vf(2)[3] != previous[3] ||
                snapshot.read_vi(3) != 7)
            {
                return {};
            }
            ee::s_vu_pair_values values{};
            values.q_a = 0x40800000u;
            values.q_b = 0x40000000u;
            return values;
        });
    if (!consumed || consumed->stall != 3 || timed.registers.vf[2][0] != words[0] ||
        timed.clock.external.q.remaining != 6)
    {
        return 25;
    }
    // An invalid evaluation cannot consume cycles or publish a result.
    const auto remaining = timed.clock.external.q.remaining;
    if (ee::issue_vu_timed_values(timed, consume, qop::waitq, {}, false, true,
        [](const ee::s_vu_register_file&, std::uint32_t, std::uint32_t)
            -> std::optional<ee::s_vu_pair_values> { return {}; }) ||
        timed.clock.external.q.remaining != remaining)
    {
        return 26;
    }
    ee::s_vu_decoded_dependencies alu{};
    alu.vi_writes = 1u << 3u;
    const auto forwarded = ee::issue_vu_timed_values(timed, alu, qop::other, {}, false, true,
        [](const ee::s_vu_register_file&, std::uint32_t, std::uint32_t)
            -> std::optional<ee::s_vu_pair_values>
        {
            ee::s_vu_pair_values values{};
            values.vi = ee::s_vu_vi_value{3,9};
            return values;
        });
    if (!forwarded || timed.registers.read_vi(3) != 9 ||
        ee::read_vu_physical_vi(timed,3) != 7 || ee::vu_physical_vi_remaining(timed,3) != 3)
    {
        return 27;
    }
    ee::advance_vu_timed(timed, 100);
    if (timed.clock.external.q.q != 0x40000000u || timed.clock.external.q.pending)
    {
        return 28;
    }
    using unit = ee::e_vu_unit;
    using policy = ee::e_vu_address_policy;
    using region = ee::e_vu_address_region;
    for (unsigned raw = 0; raw < 65536u; ++raw)
    {
        const auto a = ee::project_vu_memory_address(unit::vu1, static_cast<int>(raw), policy::observed_wrap);
        if (a.region != region::local || a.index != (raw & 1023u))
        {
            return 30;
        }
        const auto b = ee::project_vu_memory_address(unit::vu0, static_cast<int>(raw), policy::observed_wrap);
        if (raw >= 0x400u && raw < 0x440u)
        {
            if (b.region == region::local || b.region == region::unresolved)
            {
                return 31;
            }
        }
        else if ((raw & 0x400u) != 0 ? b.region != region::unresolved :
            b.region != region::local || b.index != (raw & 255u))
        {
            return 32;
        }
    }
    std::array<ee::s_vu_vector,1024> memory1{};
    regs.vi[1] = 0;
    memory1[1023] = words;
    const auto wrap = ee::execute_vu_local_memory(regs,memory1,true,op::lqd,1,2,15,
        0,{},false,policy::observed_wrap);
    if (!wrap || wrap->qword != 1023 || regs.read_vi(1) != 65535u || regs.read_vf(2) != words ||
        ee::project_vu_memory_address(unit::vu1,-1).region != region::unresolved)
    {
        return 33;
    }
    ee::s_vu1_aperture aperture{};
    const auto vf = ee::project_vu_memory_address(unit::vu0,0x402);
    const auto vi = ee::project_vu_memory_address(unit::vu0,0x421);
    const auto control = ee::project_vu_memory_address(unit::vu0,0x436);
    const auto reserved = ee::project_vu_memory_address(unit::vu0,0x433);
    if (ee::read_vu1_aperture(aperture,vf) || ee::write_vu1_aperture(aperture,vf,words,15))
    {
        return 34;
    }
    aperture.vu1_stopped = true;
    if (!ee::write_vu1_aperture(aperture,vf,words,9) ||
        ee::read_vu1_aperture(aperture,vf) != ee::s_vu_vector{words[0],0,0,words[3]} ||
        !ee::write_vu1_aperture(aperture,vi,words,8) ||
        ee::read_vu1_aperture(aperture,vi) != ee::s_vu_vector{0x5678u,0,0,0} ||
        ee::write_vu1_aperture(aperture,vi,words,15) ||
        ee::read_vu1_aperture(aperture,control) || ee::read_vu1_aperture(aperture,reserved))
    {
        return 35;
    }
    aperture.gif_stopped = true;
    aperture.control[6] = 0x12345678u;
    if (ee::read_vu1_aperture(aperture,control) != ee::s_vu_vector{0x12345678u,0,0,0} ||
        ee::write_vu1_aperture(aperture,control,words,8) ||
        ee::read_vu1_aperture(aperture,reserved))
    {
        return 36;
    }
    // Canonical aperture loads/stores reuse the same decoded transfer
    // semantics, but require a caller-owned stopped physical snapshot.
    regs.vi[1] = 0x402;
    regs.vf[2] = previous;
    const auto aperture_load = ee::execute_vu_local_memory(regs,memory,false,op::lqi,1,2,9,
        0,{},false,policy::canonical,&aperture);
    if (!aperture_load || aperture_load->region != region::vu1_vf ||
        aperture_load->qword != 0x402u || aperture_load->byte_offset != 0x4020u ||
        regs.read_vi(1) != 0x403u ||
        regs.read_vf(2) != ee::s_vu_vector{words[0],2,3,words[3]})
    {
        return 37;
    }
    regs.vi[1] = 0x422;
    regs.vi[2] = 0xabcd;
    if (!ee::execute_vu_local_memory(regs,memory,false,op::iswr,1,2,8,
        0,{},false,policy::canonical,&aperture) ||
        aperture.registers.read_vi(2) != 0xabcd ||
        ee::execute_vu_local_memory(regs,memory,false,op::iswr,1,2,4,
            0,{},false,policy::canonical,&aperture))
    {
        return 38;
    }
    regs.vi[1] = 0x436;
    const auto control_load = ee::execute_vu_local_memory(regs,memory,false,op::lq,1,2,15,
        0,{},false,policy::canonical,&aperture);
    if (!control_load || regs.read_vf(2) != ee::s_vu_vector{0x12345678u,0,0,0})
    {
        return 39;
    }
    // A failed external store cannot commit an auto-update.
    regs.vi[1] = 0x437;
    if (ee::execute_vu_local_memory(regs,memory,false,op::sqd,1,2,8,
        0,{},false,policy::canonical,&aperture) || regs.read_vi(1) != 0x437u)
    {
        return 40;
    }
    aperture.vu1_stopped = false;
    regs.vi[1] = 0x402;
    if (ee::execute_vu_local_memory(regs,memory,false,op::lqi,1,2,15,
        0,{},false,policy::canonical,&aperture) || regs.read_vi(1) != 0x402u)
    {
        return 41;
    }
    // Pinned VU0 and VU1 sources disagree on VI0 predecrement
    // address selection. The observed policy keeps the distinction;
    // VU0's resulting noncanonical bit-14 window is rejected.
    regs.vi[0] = 0;
    memory1[0] = previous;
    if (ee::execute_vu_local_memory(regs,memory,false,op::lqd,0,2,15,
        0,{},false,policy::observed_wrap) ||
        !ee::execute_vu_local_memory(regs,memory1,true,op::lqd,0,2,15,
            0,{},false,policy::observed_wrap) ||
        regs.read_vf(2) != previous || regs.read_vi(0) != 0)
    {
        return 42;
    }
    // Each canonical aperture qword has exactly one explicit class.
    for (unsigned q = 0x400u; q < 0x440u; ++q)
    {
        const auto address = ee::project_vu_memory_address(unit::vu0,static_cast<int>(q));
        const bool control_slot = q == 0x430u || q == 0x431u || q == 0x432u ||
            (q >= 0x434u && q <= 0x437u) || q == 0x43au;
        const auto expected = q < 0x420u ? region::vu1_vf : q < 0x430u ? region::vu1_vi :
            control_slot ? region::vu1_control : region::reserved;
        if (address.region != expected || address.byte_address != q * 16u || address.alias)
        {
            return 43;
        }
    }
    // Consecutive forwarded IALU results retain distinct S-stage values.
    timed = {};
    timed.registers.vi[3] = 0x1234;
    timed.registers.acc = previous;
    const auto write_pair = [&](std::uint16_t value, const ee::s_vu_vector& acc)
    {
        return ee::issue_vu_timed_values(timed,alu,qop::other,{},false,false,
            [&](const ee::s_vu_register_file&, std::uint32_t, std::uint32_t)
                -> std::optional<ee::s_vu_pair_values>
            {
                ee::s_vu_pair_values values{};
                values.vi = ee::s_vu_vi_value{3,value};
                values.acc = acc;
                return values;
            });
    };
    if (!write_pair(0x5678,words) || !write_pair(0xabcd,previous) ||
        timed.registers.read_vi(3) != 0xabcd ||
        ee::read_vu_physical_vi(timed,3) != 0x1234 ||
        ee::read_vu_physical_acc(timed) != previous)
    {
        return 44;
    }
    ee::advance_vu_timed(timed,2);
    if (ee::read_vu_physical_vi(timed,3) != 0x5678 ||
        timed.registers.read_vi(3) != 0xabcd ||
        ee::read_vu_physical_acc(timed) != words || timed.registers.acc != previous)
    {
        return 45;
    }
    ee::advance_vu_timed(timed,1);
    if (ee::read_vu_physical_vi(timed,3) != 0xabcd ||
        ee::read_vu_physical_acc(timed) != previous ||
        timed.physical_vi[3] || timed.physical_acc ||
        ee::vu_physical_vi_remaining(timed,3) != 0 ||
        ee::read_vu_physical_vi(timed,0) != 0)
    {
        return 46;
    }
    // Recognized but noncanonical EFU fixed component field must
    // not reach the bounded micro dependency/execution path.
    if (ee::project_vu_pair_dependencies(0x8000077cu | (6u<<11u),
        0x2ffu,ee::e_vu_unit::vu1) ||
        !ee::project_vu_pair_dependencies(0x8180077cu | (6u<<11u),
            0x2ffu,ee::e_vu_unit::vu1))
    {
        return 47;
    }
    // The public value API also rejects unresolved same-pair FMAC
    // and FSSET. Even caller-supplied stalls cannot commit on failure.
    timed = {};
    const ee::s_vu_decoded_dependencies flag_only{};
    const auto emit_flags = [](const ee::s_vu_register_file&, std::uint32_t, std::uint32_t)
        -> std::optional<ee::s_vu_pair_values>
    {
        ee::s_vu_pair_values values{};
        values.flags.fmac = ee::s_vu_arithmetic_flags{8u,0x41u};
        return values;
    };
    if (!ee::issue_vu_timed_values(timed,flag_only,qop::other,{},false,false,emit_flags) ||
        ee::issue_vu_timed_values(timed,flag_only,qop::other,{},false,false,
            [](const ee::s_vu_register_file&, std::uint32_t, std::uint32_t)
                -> std::optional<ee::s_vu_pair_values>
            {
                ee::s_vu_pair_values values{};
                values.flags.fmac = ee::s_vu_arithmetic_flags{0u,0u};
                values.flags.status_set = 0u;
                return values;
            },3u) ||
        timed.registers.status != 0u || !timed.pending[2].flags.fmac)
    {
        return 48;
    }
    ee::advance_vu_timed(timed,3);
    if (timed.registers.status != 0x41u || timed.registers.mac != 8u)
    {
        return 49;
    }
    // Independent DE/TE gating for all four control bits across
    // both units. Other FBRST bits cannot enable either debug stop.
    for (unsigned selected = 0; selected < 2; ++selected)
    {
        const auto debug_unit = selected == 0 ? unit::vu0 : unit::vu1;
        for (unsigned enables = 0; enables < 16; ++enables)
        {
            const unsigned fbrst = ((enables & 3u) << 2u) |
                ((enables & 12u) << 8u) | 0x303u;
            for (unsigned request = 0; request < 4; ++request)
            {
                const unsigned upper = 0x2ffu | ((request & 1u) << 28u) |
                    ((request & 2u) << 26u);
                const unsigned active = (enables >> (selected * 2u)) & request;
                const auto gate = ee::specified_vu_debug_gate(debug_unit,upper,fbrst);
                const ee::s_vu_control_cursor debug_cursor{0x100u};
                const auto stop = ee::project_vu_debug_stop(debug_cursor,debug_unit,upper,fbrst);
                if (gate.d != ((active & 1u) != 0) ||
                    gate.t != ((active & 2u) != 0) ||
                    stop.has_value() != (active != 3u))
                {
                    return 50;
                }
                if (stop && (stop->delay_pair || stop->interrupt_request != (active != 0u) ||
                    stop->resume_pc.has_value() != (active != 0u) ||
                    (stop->resume_pc && *stop->resume_pc != 0x108u) ||
                    stop->vpu_stat_stop_bits != (active << (1u + selected * 8u))))
                {
                    return 51;
                }
            }
        }
        const unsigned enables = selected == 0 ? 4u : 0x400u;
        const ee::s_vu_control_cursor debug_cursor{0x100u};
        const ee::s_vu_branch_result debug_branch{true,0x108u,0x200u,{}};
        const auto branch_stop = ee::project_vu_debug_stop(debug_cursor,debug_unit,
            0x100002ffu,enables,debug_branch);
        const ee::s_vu_branch_result malformed_branch{true,0x110u,0x200u,{}};
        const ee::s_vu_control_cursor end_slot{0x100u,{},true};
        const ee::s_vu_control_cursor last_pair{(selected == 0 ? 4096u : 16384u) - 8u};
        if (!branch_stop || !branch_stop->delay_pair || branch_stop->resume_pc != 0x200u ||
            ee::project_vu_debug_stop(debug_cursor,debug_unit,0x100002ffu,enables,malformed_branch) ||
            ee::project_vu_debug_stop(debug_cursor,debug_unit,0x900002ffu,enables,debug_branch) ||
            ee::project_vu_debug_stop(debug_cursor,debug_unit,0x500002ffu,enables) ||
            ee::project_vu_debug_stop(end_slot,debug_unit,0x100002ffu,enables) ||
            ee::project_vu_debug_stop(last_pair,debug_unit,0x100002ffu,enables))
        {
            return 52;
        }
    }
    // Distinguish ordinary PC wrap from unsupported wrapped branch/E
    // issue. Static flow may still expose wrapped candidate targets.
    for (bool vu1_cursor : {false,true})
    {
        const unsigned size = vu1_cursor ? 16384u : 4096u;
        ee::s_vu_control_cursor edge{size - 8u};
        const ee::s_vu_branch_result wrapped{true,0u,8u,{}};
        if (!ee::valid_vu_control_cursor(edge,vu1_cursor) ||
            ee::retire_vu_control_pair(edge,vu1_cursor,wrapped) ||
            ee::retire_vu_control_pair(edge,vu1_cursor,{},true) ||
            edge.pc != size - 8u || !ee::retire_vu_control_pair(edge,vu1_cursor) ||
            edge.pc != 0u)
        {
            return 53;
        }
        edge = {size - 16u};
        if (!ee::retire_vu_control_pair(edge,vu1_cursor,{},true) ||
            edge.pc != size - 8u || !edge.end_pending ||
            !ee::retire_vu_control_pair(edge,vu1_cursor) || !edge.stopped ||
            edge.pc != 0u)
        {
            return 54;
        }
        for (unsigned target : {1u,size,size+8u})
        {
            edge = {8u,target};
            if (ee::valid_vu_control_cursor(edge,vu1_cursor) ||
                ee::retire_vu_control_pair(edge,vu1_cursor) ||
                edge.pc != 8u || edge.after_delay != target)
            {
                return 55;
            }
        }
        edge = {8u,16u,true};
        if (ee::valid_vu_control_cursor(edge,vu1_cursor) ||
            ee::retire_vu_control_pair(edge,vu1_cursor) ||
            !edge.end_pending || edge.after_delay != 16u)
        {
            return 56;
        }
    }
    return 0;
}
