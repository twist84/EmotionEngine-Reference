#include <ee_reference/coprocessor_access.hpp>
#include <ee_reference/cop0_transfer.hpp>
#include <ee_reference/cop0_breakpoint.hpp>
#include <ee_reference/cop0_register_effects.hpp>

#include <array>

namespace ee = ee_reference;

static_assert(!ee::observe_cop0_write(1, 0xffffffffu).register_value);
static_assert(!ee::observe_cop0_write(8, 0xffffffffu).register_value);
static_assert(!ee::observe_cop0_write(13, 0xffffffffu).register_value);
static_assert(!ee::observe_cop0_write(15, 0xffffffffu).register_value);
static_assert(!ee::observe_cop0_write(32, 0xffffffffu).register_value);
static_assert(ee::observe_cop0_write(11, 0).register_value == 0u);
static_assert(ee::observe_cop0_write(11, 0).cause_clear_mask == 0x8000u);
static_assert(ee::observe_cop0_write(6, 47).random_value == 47u);
static_assert(!ee::observe_cop0_write(6, 48).random_value);
static_assert(ee::observe_cop0_write(6, 48).register_value == 48u);
static_assert(ee::observe_cfc1(0, 1, 0xffffffffu, 0x1234u) == 0x1234u);
static_assert(ee::observe_cfc1(15, 1, 0xffffffffu, 0x1234u) == 0x1234u);
static_assert(ee::observe_cfc1(16, 1, 0xffffffffu, 0) == 0x0183c079u);
static_assert(ee::observe_cfc1(31, 1, 0, 0) == 0x01000001u);
static_assert(!ee::observe_cfc1(31, 0, 0xffffffffu, 0));
static_assert(!ee::observe_cfc1(32, 1, 0, 0));
static_assert(!ee::observe_ctc1(0, 0xffffffffu));
static_assert(!ee::observe_ctc1(30, 0xffffffffu));
static_assert(ee::observe_ctc1(31, 0xffffffffu) == 0xffffffffu);

int main()
{
    for (unsigned index = 0; index < 32; ++index)
    {
        const auto read = ee::observe_cfc1(index, 1, 0xffffffffu, 0x1234u);
        if (read != (index < 16 ? 0x1234u : 0x0183c079u) ||
            ee::observe_ctc1(index, 0).has_value() != (index == 31))
        {
            return 1;
        }
        const auto write = ee::observe_cop0_write(index, 0x12345678u);
        const bool ignored = index == 1 || index == 8 || index == 13 || index == 15;
        if (write.register_value.has_value() == ignored ||
            write.cause_clear_mask != (index == 11 ? 0x8000u : 0u) ||
            write.random_value.has_value())
        {
            return 2;
        }
    }
    using status = ee::e_cop0_transfer_status;
    using bank = ee::e_cop0_transfer_bank;
    using value_status = ee::e_cop0_transfer_value_status;
    // Exhaust all low fields and register numbers in both directions.
    unsigned recognized = 0u;
    for (unsigned direction = 0u; direction < 2u; ++direction)
    {
        for (unsigned rd = 0u; rd < 32u; ++rd)
        {
            for (unsigned low = 0u; low < 2048u; ++low)
            {
                const auto word = 0x40010000u | (direction << 23u) | (rd << 11u) | low;
                const auto transfer = ee::classify_cop0_transfer(word);
                const bool expected = rd == 24u ? (low == 0u || (low >= 2u && low <= 7u)) :
                    rd == 25u ? (low == 0u || low == 1u || low == 3u) : low == 0u;
                if (transfer.status != (expected ? status::recognized : status::outside_fields) ||
                    transfer.rt != 1u || transfer.write != (direction != 0u))
                {
                    return 3;
                }
                recognized += expected ? 1u : 0u;
                if (expected)
                {
                    const auto projection = ee::project_cop0_transfer_value(
                        word, true, 0x80000001u, 0x12345678abcdef01ull, false);
                    if (projection.status != (direction == 0u ? value_status::read_low64 : value_status::write_low32) ||
                        projection.value != (direction == 0u ? 0xffffffff80000001ull : 0xabcdef01ull) ||
                        projection.sync_p_for_guaranteed_update != (direction != 0u))
                    {
                        return 4;
                    }
                }
            }
        }
    }
    if (recognized != 80u)
    {
        return 5;
    }
    for (unsigned rs = 0u; rs < 32u; ++rs)
    {
        if (rs != 0u && rs != 4u &&
            ee::classify_cop0_transfer(0x40000000u | (rs << 21u)).status != status::outside_family)
        {
            return 6;
        }
    }
    const auto bpc = ee::classify_cop0_transfer(0x4001c000u);
    const auto counter = ee::classify_cop0_transfer(0x4081c803u);
    const auto control = ee::classify_cop0_transfer(0x4001c800u);
    if (bpc.bank != bank::debug || bpc.index != 0u ||
        counter.bank != bank::performance_counter || counter.index != 1u ||
        control.bank != bank::performance_control || control.index != 0u ||
        ee::project_cop0_transfer_value(0x4081c803u, true, 0u, 1u, true).status !=
            value_status::counter_value_undefined ||
        ee::project_cop0_transfer_value(0x4000c000u, true, 0xffffffffu, 0u, false).status !=
            value_status::suppressed ||
        ee::project_cop0_transfer_value(0x4080c000u, true, 0u, 0xffffffffffffffffull, false).value != 0u ||
        ee::project_cop0_transfer_value(0x4000c000u, false, 0u, 0u, false).status !=
            value_status::unavailable)
    {
        return 7;
    }
    using bp_access = ee::e_cop0_breakpoint_access;
    using bp_status = ee::e_cop0_breakpoint_status;
    using bed_policy = ee::e_cop0_bed_policy;
    // All mode gates, access directions and individual condition bits.
    constexpr std::array<std::uint32_t, 8> modes{0u,8u,16u,24u,2u,10u,4u,6u};
    for (const auto mode_word : modes)
    {
        for (unsigned bit = 0u; bit < 32u; ++bit)
        {
            for (const auto access : {bp_access::instruction,bp_access::read,bp_access::write})
            {
                const bool instruction = access == bp_access::instruction;
                const unsigned enable = instruction ? 31u : access == bp_access::read ? 30u : 29u;
                const unsigned expected_mode = (mode_word & 2u) != 0u ? 0u :
                    ((mode_word >> 3u) & 3u) + 1u;
                ee::s_cop0_breakpoints bp{(1u << bit) | (1u << enable),
                    0x12345678u,0xffffff00u,0x12345678u,0xffffff00u,0u,0u};
                const auto observed = ee::observe_cop0_breakpoint(bp,mode_word,access,0x12345600u,0u);
                const auto expected = (mode_word & 4u) != 0u ? bp_status::no_match :
                    mode_word == 24u ? bp_status::invalid_context :
                    bit == (instruction ? 23u : 18u) + expected_mode ? bp_status::matched : bp_status::no_match;
                if (observed.status != expected || observed.trigger ||
                    (expected == bp_status::matched && observed.debug_exception.has_value()))
                {
                    return 8;
                }
            }
        }
    }
    ee::s_cop0_breakpoints bp{0xf7bf8007u,0x12345678u,0xffffff00u,
        0x12345678u,0xffffff00u,0xabcdecafu,0xffffu};
    const auto unknown = ee::observe_cop0_breakpoint(bp,0u,bp_access::read,0x12345604u);
    const auto match = ee::observe_cop0_breakpoint(bp,0u,bp_access::read,0x12345604u,0xcafecafu);
    const auto prose = ee::observe_cop0_breakpoint(bp,0u,bp_access::read,0x12345604u,0xcafecafu,bed_policy::prose_disable);
    const auto diagram = ee::observe_cop0_breakpoint(bp,0u,bp_access::read,0x12345604u,0xcafecafu,bed_policy::diagram_enable);
    if (unknown.status != bp_status::need_value || match.status != bp_status::matched ||
        !match.trigger || match.debug_exception || prose.debug_exception != false ||
        diagram.debug_exception != true ||
        ee::observe_cop0_breakpoint(bp,0u,bp_access::read,0x12345604u,0u).status != bp_status::no_match ||
        ee::observe_cop0_breakpoint(bp,0u,bp_access::instruction,0x12345601u).status != bp_status::invalid_context)
    {
        return 9;
    }
    bp.bpc &= ~0x8007u;
    const auto instruction_match = ee::observe_cop0_breakpoint(bp,0u,bp_access::instruction,0x12345600u,{},bed_policy::prose_disable);
    const auto write_match = ee::observe_cop0_breakpoint(bp,0u,bp_access::write,0x12345604u,0xcafecafu,bed_policy::diagram_enable);
    if (instruction_match.bpc != (bp.bpc | 1u) || instruction_match.debug_exception != true ||
        write_match.bpc != (bp.bpc | 4u) || write_match.debug_exception != false)
    {
        return 10;
    }
    for (unsigned bit = 0u; bit < 32u; ++bit)
    {
        const auto value = 1u << bit;
        if (ee::specified_breakpoint_write(0u,value).has_value() != ((0xf7bf8007u & value) != 0u) ||
            ee::specified_breakpoint_write(2u,value) != (value & ~3u) ||
            ee::specified_breakpoint_write(3u,value) != (value & ~3u) ||
            ee::specified_breakpoint_write(4u,value) != value ||
            ee::specified_breakpoint_write(1u,value))
        {
            return 11;
        }
    }
    using write_status = ee::e_cop0_register_write_status;
    const ee::s_cop0_selected_registers regs{0x12345678u,0u,33u,0xffffffffu,
        0u,0x80008c00u,0x70000440u};
    for (unsigned bit = 0u; bit < 32u; ++bit)
    {
        const auto word = 1u << bit;
        const auto context_write = ee::project_cop0_selected_write(regs,4u,word);
        if (context_write.status != write_status::projected ||
            context_write.state.context != ((regs.context & 0x007ffff0u) | (word & 0xff800000u)))
        {
            return 12;
        }
        const auto config_write = ee::project_cop0_selected_write(regs,16u,word);
        if (bit == 0u || bit == 2u)
        {
            if (config_write.status != write_status::unspecified || config_write.state != regs)
            {
                return 13;
            }
        }
        else if (config_write.status != write_status::projected ||
            config_write.state.config != (0x70000440u | (word & 0x00073007u)))
        {
            return 14;
        }
    }
    for (unsigned k0 = 0u; k0 < 8u; ++k0)
    {
        const bool valid = k0 == 0u || k0 == 2u || k0 == 3u || k0 == 7u;
        const auto config_write = ee::project_cop0_selected_write(regs,16u,0x00073000u | k0);
        if (config_write.status != (valid ? write_status::projected : write_status::unspecified) ||
            config_write.state.config != (valid ? 0x70073440u | k0 : regs.config))
        {
            return 15;
        }
    }
    for (unsigned wired = 0u; wired < 64u; ++wired)
    {
        const auto projected = ee::project_cop0_selected_write(regs,6u,wired);
        if (wired < 48u ? projected.status != write_status::projected ||
            projected.state.random != 47u || projected.state.wired != wired :
            projected.status != write_status::unspecified || projected.state != regs)
        {
            return 16;
        }
    }
    const auto compare_write = ee::project_cop0_selected_write(regs,11u,5u);
    if (compare_write.state.cause != 0x80000c00u || compare_write.state.compare != 5u ||
        ee::project_cop0_selected_write(regs,13u,0u).state != regs ||
        ee::project_cop0_selected_write(regs,9u,17u).state.count != 17u ||
        ee::project_cop0_selected_write(regs,1u,0u).status != write_status::read_only ||
        ee::project_cop0_selected_write(regs,31u,0u).status != write_status::unsupported)
    {
        return 17;
    }
    // Independent repeated single-step oracle around the 32-bit wrap.
    for (unsigned initial = 0u; initial < 16u; ++initial)
    {
        for (unsigned target = 0u; target < 16u; ++target)
        {
            std::uint32_t counter_word = 0xfffffff8u + initial;
            const std::uint32_t compare_word = 0xfffffff8u + target;
            bool hit = false;
            for (unsigned cycles = 0u; cycles < 32u; ++cycles)
            {
                const auto projected = ee::project_cop0_count_advance(
                    0xfffffff8u + initial,compare_word,0x400u,cycles);
                if (projected.count != counter_word || projected.reached_compare != hit ||
                    projected.cause != (hit ? 0x8400u : 0x400u))
                {
                    return 18;
                }
                ++counter_word;
                hit |= counter_word == compare_word;
            }
        }
    }
    if (ee::project_cop0_count_advance(5u,5u,0u,0xffffffffull).reached_compare ||
        !ee::project_cop0_count_advance(5u,5u,0u,0x100000000ull).reached_compare ||
        ee::project_cop0_count_advance(5u,5u,0x8000u,0u).cause != 0x8000u ||
        ee::project_cop0_count_advance(5u,4u,0u,0xffffffffffffffffull).count != 4u)
    {
        return 19;
    }
    return 0;
}
