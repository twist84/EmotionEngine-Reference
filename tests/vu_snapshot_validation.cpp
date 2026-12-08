#include <ee_reference/vu_cop2_transfer.hpp>

namespace ee = ee_reference;

constexpr auto unit = ee::e_vu_unit::vu0;
constexpr unsigned lower_nop = 0x8000033cu;
constexpr unsigned upper_nop = 0x2ffu;
constexpr ee::s_vu_vector words{1,2,3,4};

bool unchanged(const ee::s_vu_micro_state& state, const ee::s_vu_micro_state& before,
    const std::array<ee::s_vu_vector,256>& memory)
{
    if (state.cursor.pc != before.cursor.pc || state.timed.registers.vf != before.timed.registers.vf ||
        state.timed.registers.vi != before.timed.registers.vi ||
        state.timed.clock.vi_remaining != before.timed.clock.vi_remaining ||
        state.timed.physical_vi != before.timed.physical_vi ||
        state.timed.registers.status != before.timed.registers.status ||
        state.store_unit != before.store_unit || !state.stores[0] ||
        state.stores[0]->qword != 3 || state.stores[0]->mask != 15 ||
        state.stores[0]->value != words || memory != std::array<ee::s_vu_vector,256>{})
    {
        return false;
    }
    const auto same_vf = [](const auto& a, const auto& b)
    {
        return a.has_value() == b.has_value() &&
            (!a || (a->reg == b->reg && a->mask == b->mask && a->value == b->value));
    };
    for (unsigned slot = 0; slot < state.timed.pending.size(); ++slot)
    {
        const auto& a = state.timed.pending[slot];
        const auto& b = before.timed.pending[slot];
        if (!same_vf(a.upper,b.upper) || !same_vf(a.lower,b.lower) ||
            a.vi.has_value() != b.vi.has_value() ||
            (a.vi && (a.vi->reg != b.vi->reg || a.vi->value != b.vi->value)) ||
            a.vi_forwarded != b.vi_forwarded || a.acc != b.acc)
        {
            return false;
        }
    }
    return true;
}

ee::s_vu_micro_state make_state()
{
    ee::s_vu_micro_state state{};
    state.timed.pending[0].upper = ee::s_vu_vf_value{1,15,words};
    state.timed.pending[0].vi = ee::s_vu_vi_value{1,42};
    state.timed.clock.vi_remaining[1] = 3;
    state.timed.registers.vf[0] = words;
    state.timed.registers.vi[0] = 123;
    state.stores[0] = ee::s_vu_pending_store{3,15,words};
    state.store_unit = unit;
    return state;
}

bool rejects(ee::s_vu_micro_state state)
{
    const auto before = state;
    std::array<ee::s_vu_vector,256> memory{};
    if (ee::valid_vu_pending_writebacks(state.timed) ||
        ee::advance_vu_micro_memory(state,memory,unit,0) ||
        ee::advance_vu_micro_memory(state,memory,unit,1) ||
        ee::execute_vu_micro_pair(state,memory,unit,lower_nop,upper_nop) ||
        !unchanged(state,before,memory))
    {
        return false;
    }
    ee::advance_vu_value_writebacks(state.timed,1);
    ee::advance_vu_timed(state.timed,1);
    bool evaluated = false;
    const auto issue = ee::issue_vu_timed_values(state.timed,ee::s_vu_decoded_dependencies{},
        ee::e_vu_q_lower::other,{},false,false,
        [&](const ee::s_vu_register_file&, std::uint32_t, std::uint32_t)
            -> std::optional<ee::s_vu_pair_values>
        {
            evaluated = true;
            return ee::s_vu_pair_values{};
        }, 1);
    const auto transfer = ee::execute_vu_cop2_transfer(state,unit,
        (0x12u << 26u) | (5u << 21u) | (1u << 16u) | (2u << 11u),words);
    return !issue && !evaluated && transfer.outcome == ee::e_vu_cop2_outcome::unsupported &&
        unchanged(state,before,memory);
}

int main()
{
    for (unsigned slot = 0; slot < 4; ++slot)
    {
        for (bool upper : {false,true})
        {
            for (unsigned reg : {0u,32u,65535u})
            {
                auto state = make_state();
                auto& batch = state.timed.pending[slot];
                (upper ? batch.upper : batch.lower) = ee::s_vu_vf_value{reg,15,words};
                if (!rejects(state))
                {
                    return 1;
                }
            }
            for (unsigned mask : {0u,16u,65535u})
            {
                auto state = make_state();
                auto& batch = state.timed.pending[slot];
                (upper ? batch.upper : batch.lower) = ee::s_vu_vf_value{31,mask,words};
                if (!rejects(state))
                {
                    return 2;
                }
            }
        }
        for (unsigned reg : {0u,16u,65535u})
        {
            auto state = make_state();
            state.timed.pending[slot].vi = ee::s_vu_vi_value{reg,42};
            if (!rejects(state))
            {
                return 3;
            }
        }
    }
    auto state = make_state();
    state.timed.pending[3].lower = ee::s_vu_vf_value{31,8,words};
    state.timed.pending[3].vi = ee::s_vu_vi_value{15,99};
    std::array<ee::s_vu_vector,256> memory{};
    if (!ee::advance_vu_micro_memory(state,memory,unit,4) || memory[3] != words ||
        state.timed.registers.read_vf(1) != words ||
        state.timed.registers.read_vf(31) != ee::s_vu_vector{1,0,0,0} ||
        state.timed.registers.read_vi(1) != 42 || state.timed.registers.read_vi(15) != 99 ||
        state.timed.registers.read_vf(0) != ee::specified_vf0 ||
        state.timed.registers.read_vi(0) != 0 || state.timed.registers.vf[0] != words ||
        state.timed.registers.vi[0] != 123)
    {
        return 4;
    }
    state = make_state();
    memory = {};
    const auto before = state;
    const auto invalid_unit = static_cast<ee::e_vu_unit>(2);
    const auto invalid_policy = static_cast<ee::e_vu_address_policy>(2);
    ee::s_vu_external_inputs external{};
    external.address_policy = invalid_policy;
    if (ee::valid_vu_micro_control(state,invalid_unit) ||
        ee::valid_vu_store_queue(state,memory,invalid_unit) ||
        ee::advance_vu_micro_memory(state,memory,invalid_unit,1) ||
        ee::execute_vu_micro_pair(state,memory,invalid_unit,lower_nop,upper_nop) ||
        ee::execute_vu_micro_pair(state,memory,unit,lower_nop,upper_nop,false,external) ||
        ee::project_vu_pair_dependencies(lower_nop,upper_nop,invalid_unit) ||
        ee::project_vu_debug_stop(state.cursor,invalid_unit,upper_nop,0) ||
        ee::project_vu_memory_address(invalid_unit,0).region != ee::e_vu_address_region::unresolved ||
        ee::project_vu_memory_address(unit,0,invalid_policy).region != ee::e_vu_address_region::unresolved ||
        ee::execute_vu_local_memory(state.timed.registers,memory,false,ee::e_vu_memory_op::sqi,
            1,1,15,0,{},false,invalid_policy) ||
        !unchanged(state,before,memory))
    {
        return 5;
    }
    for (const auto valid_unit : {unit,ee::e_vu_unit::vu1})
    {
        const unsigned count = valid_unit == unit ? 256u : 1024u;
        std::array<ee::s_vu_vector,1024> data{};
        std::span<ee::s_vu_vector> local{data.data(),count};
        state = {};
        if (!ee::advance_vu_micro_memory(state,local,valid_unit,1) ||
            !ee::execute_vu_micro_pair(state,local,valid_unit,lower_nop,upper_nop) ||
            state.cursor.pc != 8 ||
            ee::project_vu_memory_address(valid_unit,0).region != ee::e_vu_address_region::local ||
            ee::project_vu_memory_address(valid_unit,0,ee::e_vu_address_policy::observed_wrap).region !=
                ee::e_vu_address_region::local)
        {
            return 6;
        }
    }
    return 0;
}
