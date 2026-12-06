#include <ee_reference/vu_micro_execution.hpp>

namespace ee = ee_reference;

int main()
{
    ee::s_vu_micro_state state{};
    std::array<ee::s_vu_vector,256> memory{};
    constexpr auto unit = ee::e_vu_unit::vu0;
    constexpr unsigned nop = 0x2ffu;
    constexpr unsigned lower_nop = 0x8000033cu;
    const auto issue = [&](unsigned lower, unsigned upper = 0x2ffu)
    {
        return ee::execute_vu_micro_pair(state, memory, unit, lower, upper);
    };
    // IADDI VI1, VI0, 6; JALR VI1, VI1. Target is captured before link.
    if (!issue(0x80000032u | (1u << 16u) | (6u << 6u)) ||
        state.timed.registers.read_vi(1) != 6 ||
        !issue(0x4a000000u | (1u << 11u) | (1u << 16u)) ||
        state.timed.registers.read_vi(1) != 3 || state.cursor.pc != 16 ||
        state.cursor.after_delay != 48u || !issue(lower_nop) || state.cursor.pc != 48)
    {
        return 1;
    }
    // LQ VF2.xyzw, 0(VI3), then ABS VF4.xyzw,VF2. Stall until the load publishes.
    state.timed.registers.vi[3] = 2;
    memory[2] = {0xbf800000u,0x40000000u,0xc0400000u,0x40800000u};
    if (!issue((15u << 21u) | (2u << 16u) | (3u << 11u)) ||
        state.timed.registers.read_vf(2)[0] != 0)
    {
        return 2;
    }
    const auto abs = issue(lower_nop, 0x1fdu | (15u << 21u) | (4u << 16u) | (2u << 11u));
    if (!abs || abs->stall != 3 || state.timed.registers.read_vf(4)[0] != 0)
    {
        return 3;
    }
    ee::advance_vu_timed(state.timed,3);
    if (state.timed.registers.read_vf(4) != ee::s_vu_vector{0x3f800000u,0x40000000u,0x40400000u,0x40800000u})
    {
        return 4;
    }
    // Literal is retained for the next MAXi instruction; lower word is not decoded.
    if (!issue(0x40a00000u, nop | 0x80000000u) || state.i != 0x40a00000u ||
        !issue(lower_nop, 0x1du | (8u << 21u) | (5u << 6u) | (4u << 11u)))
    {
        return 5;
    }
    ee::advance_vu_timed(state.timed,3);
    if (state.timed.registers.read_vf(5)[0] != 0x40a00000u)
    {
        return 6;
    }
    const auto pc = state.cursor.pc;
    if (issue(lower_nop, 0x3bu) || state.cursor.pc != pc ||
        !issue(lower_nop, nop | 0x40000000u) || !state.cursor.end_pending ||
        issue(15u << 21u) || !issue(lower_nop) || !state.cursor.stopped ||
        issue(lower_nop))
    {
        return 7;
    }
    // ACC forwarding and independent delayed MAC/STATUS publication.
    state = {};
    state.timed.registers.vf[1] = {0x40000000u,0,0,0};
    state.timed.registers.vf[2] = {0x40400000u,0,0,0};
    const unsigned fields = (8u << 21u) | (1u << 11u) | (2u << 16u);
    const auto mula = issue(lower_nop, 0x2beu | fields);
    const auto madd = issue(lower_nop, 0x29u | fields | (3u << 6u));
    if (!mula || !madd || madd->stall != 0 || state.timed.registers.acc[0] != 0x40c00000u ||
        state.timed.registers.read_vf(3)[0] != 0)
    {
        return 8;
    }
    ee::advance_vu_timed(state.timed,3);
    if (state.timed.registers.read_vf(3)[0] != 0x41400000u)
    {
        return 9;
    }
    // SUB.x produces zero. Flags remain unchanged until four cycles.
    if (!issue(lower_nop, 0x2cu | (8u << 21u) | (1u << 11u) | (1u << 16u) | (4u << 6u)) ||
        state.timed.registers.mac != 0)
    {
        return 10;
    }
    const unsigned fsand = 0x2c000000u | (5u << 16u) | 0x41u;
    if (!issue(fsand) || state.timed.registers.read_vi(5) != 0)
    {
        return 11;
    }
    ee::advance_vu_timed(state.timed,2);
    if (state.timed.registers.mac != 8 || state.timed.registers.status != 0x41u ||
        !issue(fsand) || state.timed.registers.read_vi(5) != 0x41u)
    {
        return 12;
    }
    if (!issue(0x2a000000u) || state.timed.registers.status != 0x41u)
    {
        return 13;
    }
    ee::advance_vu_timed(state.timed,3);
    if (state.timed.registers.status != 1u)
    {
        return 14;
    }
    // CLIP history is accumulated at retirement, FCSET wins same pair.
    const unsigned clip = 0x1ffu | (14u << 21u) | (1u << 11u);
    if (!issue(lower_nop, clip) || !issue(lower_nop, clip))
    {
        return 15;
    }
    ee::advance_vu_timed(state.timed,3);
    if (state.timed.registers.clip != 65u ||
        !issue(0x22001234u, clip))
    {
        return 16;
    }
    ee::advance_vu_timed(state.timed,3);
    if (state.timed.registers.clip != 0x1234u ||
        !issue(0x38000000u | (6u << 16u)) || state.timed.registers.read_vi(6) != 0x234u)
    {
        return 17;
    }
    // R is forwarded independently from the delayed VF output.
    state = {};
    state.timed.registers.vf[1][0] = 0x3f800010u;
    if (!issue(0x8000043eu | (1u << 11u)) || state.r != 0x10u ||
        !issue(0x8000043cu) || state.r != 0x21u ||
        !issue(0x8000043du | (8u << 21u) | (2u << 16u)) ||
        state.timed.registers.read_vf(2)[0] != 0)
    {
        return 18;
    }
    ee::advance_vu_timed(state.timed,3);
    if (state.timed.registers.read_vf(2)[0] != 0x3f800021u ||
        !issue(0x8000043fu | (1u << 11u)) || state.r != 0x31u ||
        issue(0x8000043eu | (1u << 16u)))
    {
        return 19;
    }
    const unsigned xitop = 0x800006bdu | (7u << 16u);
    if (issue(xitop) ||
        !ee::execute_vu_micro_pair(state,memory,unit,xitop,nop,false,{{},0x3abu}) ||
        state.timed.registers.read_vi(7) != 0xabu ||
        issue(0x800006bcu | (7u << 16u)))
    {
        return 20;
    }
    std::array<ee::s_vu_vector,1024> memory1{};
    constexpr auto vu1 = ee::e_vu_unit::vu1;
    if (!ee::execute_vu_micro_pair(state,memory1,vu1,xitop,nop,false,{{},0x7abu}) ||
        state.timed.registers.read_vi(7) != 0x3abu ||
        !ee::execute_vu_micro_pair(state,memory1,vu1,0x800006bcu | (7u << 16u),nop,false,{0x123u,{}}) ||
        state.timed.registers.read_vi(7) != 0x123u)
    {
        return 21;
    }
    // Ordered micro reads and delayed external store publication.
    state = {};
    memory[3] = {1,2,3,4};
    state.timed.registers.vi[1] = 3;
    state.timed.registers.vi[2] = 0xabcd;
    state.timed.registers.vf[2] = {11,22,33,44};
    const unsigned sq = 0x02000000u | (8u << 21u) | (1u << 16u) | (2u << 11u);
    const unsigned isw = 0x0a000000u | (1u << 21u) | (2u << 16u) | (1u << 11u);
    const unsigned lq = (15u << 21u) | (3u << 16u) | (1u << 11u);
    if (!issue(sq) || memory[3] != ee::s_vu_vector{1,2,3,4} ||
        !issue(isw) || !issue(lq) || memory[3] != ee::s_vu_vector{1,2,3,4})
    {
        return 22;
    }
    const auto pc_before = state.cursor.pc;
    if (issue(lower_nop,0x3bu) || state.cursor.pc != pc_before ||
        memory[3] != ee::s_vu_vector{1,2,3,4} ||
        !issue(lower_nop) || memory[3] != ee::s_vu_vector{11,2,3,4})
    {
        return 23;
    }
    if (!ee::advance_vu_micro_memory(state,memory,unit,1) ||
        memory[3] != ee::s_vu_vector{11,2,3,0xabcdu} ||
        state.timed.registers.read_vf(3)[0] != 0 ||
        !ee::advance_vu_micro_memory(state,memory,unit,1) ||
        state.timed.registers.read_vf(3) != memory[3] || state.store_unit)
    {
        return 24;
    }
    // A resource stall must retire older pending stores before issue.
    state.timed.registers.vi[1] = 3;
    if (!issue(sq) || !issue(0x800003bcu | (3u << 21u) | (3u << 23u)) ||
        !issue(0x800003bfu) || state.store_unit)
    {
        return 25;
    }
    // Explicit source-observed wrapping, canonical default unchanged.
    state = {};
    state.timed.registers.vi[1] = 256;
    memory[0] = {9,8,7,6};
    if (issue(lq) ||
        !ee::execute_vu_micro_pair(state,memory,unit,lq,nop,false,
            {{},{},ee::e_vu_address_policy::observed_wrap}) ||
        !ee::advance_vu_micro_memory(state,memory,unit,3) ||
        state.timed.registers.read_vf(3) != memory[0])
    {
        return 26;
    }
    // A malformed pending store or a different unit cannot publish.
    state = {};
    state.store_unit = unit;
    state.stores[0] = ee::s_vu_pending_store{256,8,{1,2,3,4}};
    const auto before = memory[0];
    if (ee::advance_vu_micro_memory(state,memory,unit,1) ||
        issue(lower_nop) || memory[0] != before || !state.stores[0])
    {
        return 27;
    }
    state.stores[0] = ee::s_vu_pending_store{0,8,{99,0,0,0}};
    if (ee::advance_vu_micro_memory(state,memory1,vu1,1) ||
        !ee::advance_vu_micro_memory(state,memory,unit,0) ||
        memory[0] != before || !state.stores[0] ||
        !ee::advance_vu_micro_memory(state,memory,unit,100) ||
        memory[0][0] != 99 || state.store_unit)
    {
        return 28;
    }
    // XGKICK captures exact published packet words with wrap and
    // explicit transfer identity. No automatic PATH1 arbitration.
    state = {};
    memory1 = {};
    memory1[1023] = {0x8001u,0x10000000u,0,0};
    memory1[0] = {1,2,3,4};
    state.timed.registers.vi[1] = 0xffffu;
    const unsigned xgkick = 0x800006fcu | (1u << 11u);
    const ee::s_vu_external_inputs kick_input{{},{},ee::e_vu_address_policy::canonical,
        ee::s_vu_path1_inputs{1,false}};
    if (ee::execute_vu_micro_pair(state,memory1,vu1,xgkick,nop) ||
        ee::execute_vu_micro_pair(state,memory,unit,xgkick,nop,false,kick_input) ||
        !ee::execute_vu_micro_pair(state,memory1,vu1,xgkick,nop,false,kick_input) ||
        !state.path1.pending || state.path1.pending->start_qword != 1023u ||
        state.path1.pending->qwords != 2u || state.path1.pending->words[1] != memory1[0] ||
        state.path1.published)
    {
        return 29;
    }
    const auto kick_pc = state.cursor.pc;
    memory1[0] = {5,6,7,8};
    if (ee::execute_vu_micro_pair(state,memory1,vu1,xgkick,nop,false,kick_input) ||
        state.cursor.pc != kick_pc || ee::publish_vu_path1(state.path1,1,false) ||
        ee::publish_vu_path1(state.path1,2,true) ||
        !ee::publish_vu_path1(state.path1,1,true) || ee::cancel_vu_path1(state.path1,1))
    {
        return 30;
    }
    const auto packet = ee::consume_vu_path1(state.path1,1);
    if (!packet || packet->words[1] != ee::s_vu_vector{1,2,3,4} ||
        ee::consume_vu_path1(state.path1,1) ||
        ee::execute_vu_micro_pair(state,memory1,vu1,xgkick,nop,false,kick_input))
    {
        return 31;
    }
    auto next_kick = kick_input;
    next_kick.path1 = ee::s_vu_path1_inputs{2,false};
    if (!ee::execute_vu_micro_pair(state,memory1,vu1,xgkick,nop,false,next_kick) ||
        !ee::publish_vu_path1(state.path1,2,true))
    {
        return 32;
    }
    next_kick.path1 = ee::s_vu_path1_inputs{3,true};
    state.timed.registers.vf[4] = {0xbf800000u,0,0,0};
    const unsigned upper_abs = 0x1fdu | (8u << 21u) | (5u << 16u) | (4u << 11u);
    const auto second = ee::execute_vu_micro_pair(state,memory1,vu1,xgkick,
        upper_abs,false,next_kick);
    const auto held_pc = state.cursor.pc;
    if (!second || second->stall != 0 || !state.path1.waiting_predecessor ||
        !state.path1.pending || state.path1.pending->identity != 3 ||
        ee::execute_vu_micro_pair(state,memory1,vu1,lower_nop,nop) ||
        state.cursor.pc != held_pc || ee::publish_vu_path1(state.path1,3,true) ||
        !ee::advance_vu_micro_memory(state,memory1,vu1,3) ||
        state.timed.registers.read_vf(5)[0] != 0x3f800000u ||
        !ee::consume_vu_path1(state.path1,2) ||
        !ee::publish_vu_path1(state.path1,3,true) || state.path1.waiting_predecessor ||
        !ee::execute_vu_micro_pair(state,memory1,vu1,lower_nop,nop))
    {
        return 33;
    }
    if (!ee::consume_vu_path1(state.path1,3))
    {
        return 36;
    }
    // External predecessor without local packet ownership: release is
    // explicit, or a matching pending request can be cancelled.
    next_kick.path1 = ee::s_vu_path1_inputs{4,true};
    if (!ee::execute_vu_micro_pair(state,memory1,vu1,xgkick,nop,false,next_kick) ||
        !state.path1.waiting_predecessor || !ee::cancel_vu_path1(state.path1,4) ||
        state.path1.waiting_predecessor ||
        ee::execute_vu_micro_pair(state,memory1,vu1,xgkick,nop,false,next_kick))
    {
        return 37;
    }
    // Older stores remain unpublished; an early kick is rejected
    // transactionally. After explicit elapsed time it sees new data.
    state = {};
    memory1 = {};
    memory1[1] = {0x8001u,0x10000000u,0,0};
    state.timed.registers.vi[1] = 1;
    state.timed.registers.vi[2] = 2;
    state.timed.registers.vf[3] = {9,8,7,6};
    const unsigned payload_sq = 0x02000000u | (15u << 21u) |
        (2u << 16u) | (3u << 11u);
    if (!ee::execute_vu_micro_pair(state,memory1,vu1,payload_sq,nop) ||
        ee::execute_vu_micro_pair(state,memory1,vu1,xgkick,nop,false,kick_input) ||
        memory1[2] != ee::s_vu_vector{} || state.path1.pending ||
        !ee::advance_vu_micro_memory(state,memory1,vu1,3) ||
        !ee::execute_vu_micro_pair(state,memory1,vu1,xgkick,nop,false,kick_input) ||
        !state.path1.pending || state.path1.pending->words[1] != ee::s_vu_vector{9,8,7,6})
    {
        return 34;
    }
    // Missing EOP and oversized chains never fabricate a transfer.
    memory1 = {};
    const auto no_eop = ee::snapshot_vu_path1(memory1,0,3);
    memory1[0] = {0xffffu,0x10000000u,0,0};
    const auto oversized = ee::snapshot_vu_path1(memory1,0,3);
    if (no_eop || no_eop.error() != ee::e_vu_path1_error::no_eop ||
        oversized || oversized.error() != ee::e_vu_path1_error::packet_limit ||
        ee::snapshot_vu_path1(memory1,0,0))
    {
        return 35;
    }
    // Synthetic flag timing: an operand RAW stall moves the common T
    // stage of the lower flag read, but the flag read alone never waits.
    state = {};
    state.timed.registers.vf[1][0] = 0x40000000u;
    const unsigned sub_zero = 0x2cu | (8u << 21u) | (1u << 11u) |
        (1u << 16u) | (4u << 6u);
    const unsigned read_after_stall = 0x1fdu | (8u << 21u) |
        (5u << 16u) | (4u << 11u);
    if (!issue(lower_nop,sub_zero) || !issue(fsand) ||
        state.timed.registers.read_vi(5) != 0)
    {
        return 38;
    }
    const auto flag_stall = issue(fsand,read_after_stall);
    if (!flag_stall || flag_stall->stall != 2u ||
        state.timed.registers.read_vi(5) != 0x41u ||
        state.timed.registers.mac != 8u)
    {
        return 39;
    }
    // Same-pair FMAC/FSSET remains unresolved and transactional, even
    // if the rejected pair would have waited for an older VF result.
    state = {};
    state.timed.registers.vf[1][0] = 0x40000000u;
    constexpr unsigned clear_sticky = 0x2a000000u;
    const unsigned dependent_sub = 0x2cu | (8u << 21u) |
        (4u << 11u) | (4u << 16u) | (6u << 6u);
    if (!issue(lower_nop,sub_zero))
    {
        return 40;
    }
    const auto flag_pc = state.cursor.pc;
    if (issue(clear_sticky,dependent_sub) || state.cursor.pc != flag_pc ||
        state.timed.registers.status != 0u ||
        state.timed.clock.vf_remaining[4][0] != 3u ||
        !state.timed.pending[2].flags.fmac ||
        state.timed.registers.read_vf(6)[0] != 0u)
    {
        return 41;
    }
    // Older FMAC then FSSET, or FSSET then younger FMAC: current
    // remains independent and sticky effects merge at retirement.
    for (unsigned order = 0; order < 2; ++order)
    {
        state = {};
        state.timed.registers.vf[1][0] = 0x40000000u;
        if (!(order == 0 ? issue(lower_nop,sub_zero) : issue(clear_sticky)) ||
            !(order == 0 ? issue(clear_sticky) : issue(lower_nop,sub_zero)))
        {
            return 42;
        }
        ee::advance_vu_timed(state.timed,2);
        if (state.timed.registers.status != (order == 0 ? 0x41u : 0u))
        {
            return 43;
        }
        ee::advance_vu_timed(state.timed,1);
        if (state.timed.registers.status != (order == 0 ? 1u : 0x41u) ||
            state.timed.registers.mac != 8u)
        {
            return 44;
        }
    }
    // Negative product, positive final MADD result. Product sign is
    // sticky only, not part of current STATUS or per-lane MAC.
    state = {};
    state.timed.registers.vf[1][0] = 0x40000000u;
    state.timed.registers.vf[2][0] = 0xbf800000u;
    state.timed.registers.acc[0] = 0x40800000u;
    if (!issue(lower_nop,0x29u | fields | (3u << 6u)) ||
        state.timed.registers.status != 0u)
    {
        return 45;
    }
    ee::advance_vu_timed(state.timed,3);
    if (state.timed.registers.read_vf(3)[0] != 0x40000000u ||
        state.timed.registers.mac != 0u || state.timed.registers.status != 0x80u)
    {
        return 46;
    }
    // CLIP and FCSET on adjacent issue cycles retain their chronology;
    // the same-pair replacement case was tested above.
    for (unsigned order = 0; order < 2; ++order)
    {
        state = {};
        state.timed.registers.vf[1][0] = 0x40000000u;
        constexpr unsigned set_clip = 0x22001234u;
        if (!(order == 0 ? issue(lower_nop,clip) : issue(set_clip)) ||
            !(order == 0 ? issue(set_clip) : issue(lower_nop,clip)))
        {
            return 47;
        }
        ee::advance_vu_timed(state.timed,2);
        if (state.timed.registers.clip != (order == 0 ? 1u : 0x1234u))
        {
            return 48;
        }
        ee::advance_vu_timed(state.timed,1);
        if (state.timed.registers.clip != (order == 0 ? 0x1234u : 0x48d01u))
        {
            return 49;
        }
    }
    // FDIV at T=0, FSSET at T=2/3/4, so S is at 6/7/8.
    // Only T=3 creates coincident retirement. Q-before-FSSET is
    // an explicit provisional model, not a hardware timing verdict.
    for (unsigned offset = 2; offset <= 4; ++offset)
    {
        state = {};
        state.timed.registers.vf[1][0] = 0x3f800000u;
        if (!issue(0x800003bcu | (1u << 11u)))
        {
            return 50;
        }
        ee::advance_vu_timed(state.timed,offset - 1u);
        if (!issue(clear_sticky) ||
            ee::vu_fdiv_fsset_coincident(state.timed) != (offset == 3u))
        {
            return 51;
        }
        ee::advance_vu_timed(state.timed,6u - offset);
        if (state.timed.registers.status != (offset == 3u ? 0x20u : 0x820u) ||
            state.timed.clock.external.q.pending)
        {
            return 52;
        }
        ee::advance_vu_timed(state.timed,1);
        if (state.timed.registers.status != (offset == 2u ? 0x820u : 0x20u) ||
            ee::vu_fdiv_fsset_coincident(state.timed))
        {
            return 53;
        }
    }
    // WAITQ consumes a resource stall and publishes the outstanding
    // FDIV flags; the following FSAND sees both current and sticky D.
    state = {};
    state.timed.registers.vf[1][0] = 0x3f800000u;
    const unsigned read_div_flags = 0x2c000000u | (5u << 16u) |
        (1u << 21u) | 0x20u;
    if (!issue(0x800003bcu | (1u << 11u)) || !issue(read_div_flags) ||
        state.timed.registers.read_vi(5) != 0u)
    {
        return 54;
    }
    const auto flag_wait = issue(0x800003bfu);
    if (!flag_wait || flag_wait->stall != 5u || !issue(read_div_flags) ||
        state.timed.registers.read_vi(5) != 0x820u)
    {
        return 55;
    }
    // E stops pair issue after exactly one delay pair. Older FDIV
    // publication continues with explicit elapsed time while stopped.
    state = {};
    state.timed.clock.external.q.q = 0x11223344u;
    state.timed.registers.vf[1][0] = 0x40800000u;
    state.timed.registers.vf[2][0] = 0x40000000u;
    if (!issue(0x800003bcu | (1u << 11u) | (2u << 16u),nop | 0x40000000u) ||
        !state.cursor.end_pending || !issue(lower_nop) || !state.cursor.stopped ||
        state.cursor.pc != 16u || state.timed.clock.external.q.remaining != 5u ||
        issue(lower_nop) || !ee::advance_vu_micro_memory(state,memory,unit,4u) ||
        state.timed.clock.external.q.q != 0x11223344u ||
        !ee::advance_vu_micro_memory(state,memory,unit,1u) ||
        state.timed.clock.external.q.q != 0x40000000u || state.timed.clock.external.q.pending)
    {
        return 56;
    }
    // VU1 EFU continues independently of pair issue after E; VU0
    // cannot issue this EFU operation. Compare against the same
    // numerical candidate, not an independent physical precision oracle.
    state = {};
    state.timed.registers.vf[1] = {0x3f800000u,0x40000000u,0x40400000u,0x40800000u};
    state.timed.clock.external.p.p = 0x11223344u;
    const unsigned esum = 0x81e0077eu | (1u << 11u);
    const auto expected_p = ee::evaluate_vu_efu_candidate(ee::e_vu_efu_op::esum,
        state.timed.registers.vf[1],0u,true);
    if (!expected_p || issue(esum,nop | 0x40000000u) ||
        !ee::execute_vu_micro_pair(state,memory1,vu1,esum,nop | 0x40000000u) ||
        !ee::execute_vu_micro_pair(state,memory1,vu1,lower_nop,nop) ||
        !state.cursor.stopped || state.cursor.pc != 16u ||
        state.timed.clock.external.p.p != 0x11223344u ||
        !ee::advance_vu_micro_memory(state,memory1,vu1,expected_p->latency - 3u) ||
        state.timed.clock.external.p.p != 0x11223344u ||
        !ee::advance_vu_micro_memory(state,memory1,vu1,1u) ||
        state.timed.clock.external.p.p != expected_p->bits ||
        state.timed.clock.external.p.pending)
    {
        return 57;
    }
    // Explicit debug context is required even if the eventual enable
    // is clear. A disabled D does not stop either VU.
    state = {};
    ee::s_vu_external_inputs debug_input{};
    constexpr unsigned d_nop = nop | 0x10000000u;
    constexpr unsigned t_nop = nop | 0x08000000u;
    if (issue(lower_nop,d_nop) || state.cursor.pc != 0u)
    {
        return 58;
    }
    debug_input.fbrst = 0x400u;
    if (!ee::execute_vu_micro_pair(state,memory,unit,lower_nop,d_nop,false,debug_input) ||
        state.cursor.stopped || state.debug_stop || state.cursor.pc != 8u)
    {
        return 59;
    }
    // Enabled ordinary D stops after the issued pair, but its pending
    // upper arithmetic is not discarded or immediately published.
    state = {};
    state.timed.registers.vf[1][0] = 0x40000000u;
    debug_input.fbrst = 4u;
    if (!ee::execute_vu_micro_pair(state,memory,unit,lower_nop,
            sub_zero | 0x10000000u,false,debug_input) ||
        !state.cursor.stopped || state.cursor.pc != 8u ||
        !state.debug_stop || state.debug_stop->unit != unit ||
        state.debug_stop->resume_pc != 8u || state.debug_stop->vpu_stat_stop_bits != 2u ||
        state.timed.registers.status != 0u || issue(lower_nop) ||
        !ee::advance_vu_micro_memory(state,memory,unit,3u) ||
        state.timed.registers.status != 0x41u)
    {
        return 60;
    }
    // A branch with T executes exactly one delay pair before the stop.
    // A rejected nested branch must leave the pending event intact.
    state = {};
    debug_input.fbrst = 8u;
    constexpr unsigned branch_forward = 0x40000003u;
    if (!ee::execute_vu_micro_pair(state,memory,unit,branch_forward,t_nop,false,debug_input) ||
        state.cursor.stopped || state.cursor.pc != 8u ||
        state.cursor.after_delay != 32u || !state.debug_after_delay ||
        state.debug_stop || issue(branch_forward) ||
        state.cursor.pc != 8u || !state.debug_after_delay ||
        !issue(0x80000032u | (1u << 16u) | (6u << 6u)) ||
        state.timed.registers.read_vi(1) != 6u ||
        !state.cursor.stopped || state.cursor.pc != 32u || state.debug_after_delay ||
        !state.debug_stop || state.debug_stop->resume_pc != 32u ||
        state.debug_stop->vpu_stat_stop_bits != 4u)
    {
        return 61;
    }
    // Unit-specific T gate and stop cause; enabled D+T and D+E are
    // unestablished combinations, even when an upper RAW stall exists.
    state = {};
    debug_input.fbrst = 0x800u;
    if (!ee::execute_vu_micro_pair(state,memory1,vu1,lower_nop,t_nop,false,debug_input) ||
        !state.debug_stop || state.debug_stop->unit != vu1 ||
        state.debug_stop->vpu_stat_stop_bits != 0x400u)
    {
        return 62;
    }
    state = {};
    state.timed.registers.vf[1][0] = 0x40000000u;
    debug_input.fbrst = 12u;
    if (!issue(lower_nop,sub_zero) ||
        ee::execute_vu_micro_pair(state,memory,unit,lower_nop,
            read_after_stall | 0x18000000u,false,debug_input) ||
        ee::execute_vu_micro_pair(state,memory,unit,lower_nop,
            read_after_stall | 0x50000000u,false,debug_input) ||
        state.cursor.pc != 8u || state.cursor.stopped || state.debug_stop ||
        state.timed.clock.vf_remaining[4][0] != 3u ||
        state.timed.registers.status != 0u)
    {
        return 63;
    }
    // Opt-in manual M-release latch: only VU0, persistent over
    // unmarked pairs, cleared on normal E-delay termination.
    state = {};
    constexpr unsigned m_nop = nop | 0x20000000u;
    ee::s_vu_external_inputs m_input{};
    m_input.primary_m_release = true;
    if (issue(lower_nop,m_nop) ||
        ee::execute_vu_micro_pair(state,memory1,vu1,lower_nop,m_nop,false,m_input) ||
        state.m_release || state.cursor.pc != 0u ||
        !ee::execute_vu_micro_pair(state,memory,unit,lower_nop,m_nop,false,m_input) ||
        !state.m_release || !issue(lower_nop) || !state.m_release ||
        ee::execute_vu_micro_pair(state,memory,unit,lower_nop,d_nop,false,debug_input) ||
        !state.m_release || !issue(lower_nop,nop | 0x40000000u) ||
        !state.m_release || !state.cursor.end_pending ||
        !issue(lower_nop) || !state.cursor.stopped || state.m_release)
    {
        return 64;
    }
    // Delay placement, including a branch-looking I literal, is
    // distinct from decoding the literal as a control instruction.
    state = {};
    if (!issue(lower_nop,nop | 0x40000000u) ||
        issue(branch_forward) || issue(lower_nop,nop | 0x40000000u) ||
        issue(lq) || state.cursor.pc != 8u || !state.cursor.end_pending ||
        !issue(branch_forward,nop | 0x80000000u) ||
        state.i != branch_forward || !state.cursor.stopped || state.cursor.pc != 16u)
    {
        return 65;
    }
    // A pending store still retires at its nominal S boundary after E.
    state = {};
    memory[3] = {};
    state.timed.registers.vi[1] = 3;
    state.timed.registers.vf[2] = {11,22,33,44};
    if (!issue(sq) || !issue(lower_nop,nop | 0x40000000u) ||
        !issue(lower_nop) || !state.cursor.stopped || !state.store_unit ||
        memory[3] != ee::s_vu_vector{} ||
        !ee::advance_vu_micro_memory(state,memory,unit,1u) ||
        state.store_unit || memory[3] != ee::s_vu_vector{11,0,0,0})
    {
        return 66;
    }
    // Malformed public delay state cannot commit time or memory.
    state = {};
    state.cursor.after_delay = 4096u;
    state.store_unit = unit;
    state.stores[0] = ee::s_vu_pending_store{3u,8u,{99,0,0,0}};
    if (issue(lower_nop) || ee::advance_vu_micro_memory(state,memory,unit,1u) ||
        !state.stores[0] || state.cursor.pc != 0u || memory[3][0] != 11u)
    {
        return 67;
    }
    // A debug event carries a unit and an exact resume cursor. Wrong
    // unit and malformed cause are rejected even for elapsed-time calls.
    state = {};
    state.cursor = {8u,{},false,true};
    state.debug_stop = ee::s_vu_debug_event{vu1,8u,0x200u};
    if (ee::advance_vu_micro_memory(state,memory,unit,1u) ||
        !ee::advance_vu_micro_memory(state,memory1,vu1,1u))
    {
        return 68;
    }
    state.debug_stop->vpu_stat_stop_bits = 0x600u;
    if (ee::advance_vu_micro_memory(state,memory1,vu1,1u))
    {
        return 69;
    }
    // Outstanding PATH1 ownership is not equivalent to a completed
    // FLUSH. E with a live request is outside this bounded model.
    state = {};
    memory1 = {};
    memory1[1] = {0x8001u,0x10000000u,0,0};
    state.timed.registers.vi[1] = 1;
    if (!ee::execute_vu_micro_pair(state,memory1,vu1,xgkick,nop,false,kick_input) ||
        ee::execute_vu_micro_pair(state,memory1,vu1,lower_nop,nop | 0x40000000u) ||
        state.cursor.pc != 8u || !state.path1.pending ||
        !ee::publish_vu_path1(state.path1,1,true) ||
        ee::execute_vu_micro_pair(state,memory1,vu1,lower_nop,nop | 0x40000000u) ||
        !ee::consume_vu_path1(state.path1,1) ||
        !ee::execute_vu_micro_pair(state,memory1,vu1,lower_nop,nop | 0x40000000u) ||
        !ee::execute_vu_micro_pair(state,memory1,vu1,lower_nop,nop) ||
        !state.cursor.stopped)
    {
        return 70;
    }
    // MAX is vector-vector; MAXx is the distinct broadcast leaf.
    // The base mnemonic's last character is not a broadcast suffix.
    state = {};
    state.timed.registers.vf[1] = {0x40000000u,0x40000000u,0x40000000u,0x40000000u};
    state.timed.registers.vf[2] = {0x3f800000u,0x40400000u,0x3f000000u,0x40800000u};
    constexpr unsigned max_fields = (15u << 21u) | (1u << 11u) |
        (2u << 16u) | (3u << 6u);
    if (!issue(lower_nop,0x2bu | max_fields) ||
        !issue(lower_nop,0x10u | (max_fields & ~(31u << 6u)) | (4u << 6u)) ||
        !ee::advance_vu_micro_memory(state,memory,unit,3u) ||
        state.timed.registers.read_vf(3) !=
            ee::s_vu_vector{0x40000000u,0x40400000u,0x40000000u,0x40800000u} ||
        state.timed.registers.read_vf(4) != state.timed.registers.read_vf(1) ||
        state.timed.registers.mac != 0u || state.timed.registers.status != 0u)
    {
        return 71;
    }
    return 0;
}
