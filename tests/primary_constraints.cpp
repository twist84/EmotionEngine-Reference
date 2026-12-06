#include <ee_reference/primary_constraints.hpp>
#include <ee_reference/vu_observations.hpp>
#include <ee_reference/coprocessor_access.hpp>

namespace ee = ee_reference;
using constraint = ee::e_spec_constraint;

static_assert(ee::specified_wired_value(47) == constraint::matches);
static_assert(ee::specified_wired_value(48) == constraint::outside);
static_assert(ee::specified_xitop(ee::e_vu_unit::vu0, 0xffffu) == 0xffu);
static_assert(ee::specified_xitop(ee::e_vu_unit::vu1, 0xffffu) == 0x3ffu);

static_assert(ee::specified_vu_fmac_read_spacing == ee::observed_vu1_vf_ready_delay);
static_assert(ee::specified_vu_div_read_spacing == 7);

int main()
{
    for (unsigned index = 0; index < 32; ++index)
    {
        if (ee::specified_fcr_index(false, index) !=
                (index == 0 || index == 31 ? constraint::matches : constraint::outside) ||
            ee::specified_fcr_index(true, index) !=
                (index == 31 ? constraint::matches : constraint::outside))
        {
            return 1;
        }
    }
    // The peer read aliases are deliberately not promoted to defined operands.
    if (ee::specified_fcr_index(false, 1) != constraint::outside ||
        !ee::observe_cfc1(1, 1, 0, 0x1234u))
    {
        return 2;
    }
    for (const auto& row : ee::vu_dispatch_observations)
    {
        const ee::s_instruction* selected = nullptr;
        for (const auto& instruction : ee::all_instructions())
        {
            if (instruction.domain == ee::e_domain::vu_lower && instruction.name == row.name)
            {
                selected = &instruction;
            }
        }
        if (!selected ||
            ee::specified_vu_unit(*selected, ee::e_vu_unit::vu0) !=
                (row.name == "xitop" ? constraint::matches : constraint::outside) ||
            ee::specified_vu_unit(*selected, ee::e_vu_unit::vu1) != constraint::matches)
        {
            return 3;
        }
        const bool external = row.name == "xitop" || row.name == "xtop" || row.name == "xgkick";
        if (ee::specified_vu_e_delay(*selected, true) !=
            (external ? constraint::outside : constraint::no_observation))
        {
            return 4;
        }
    }
    for (const auto& row : ee::specified_encodings)
    {
        const auto decoded = ee::decode(row.domain, row.value);
        if (!decoded.instruction || decoded.instruction->name != row.name ||
            (row.mask & decoded.instruction->mask) != decoded.instruction->mask ||
            (row.value & decoded.instruction->mask) != decoded.instruction->value)
        {
            return 5;
        }
        for (unsigned bit = 0; bit < 32; ++bit)
        {
            const auto mask = std::uint32_t{1} << bit;
            const auto word = row.value ^ mask;
            if (ee::specified_encoding_fields(*decoded.instruction, word) !=
                ((row.mask & mask) ? constraint::outside : constraint::matches))
            {
                return 6;
            }
        }
        if (row.domain == ee::e_domain::vu_upper)
        {
            // All control-bit combinations preserve the upper opcode
            // and fixed fields; this does not establish pair legality.
            for (unsigned control = 0; control < 32; ++control)
            {
                const auto raw = row.value | (control << 27u);
                const auto selected = ee::decode(row.domain,raw);
                if (selected.instruction != decoded.instruction ||
                    ee::specified_encoding_fields(*decoded.instruction,raw) != constraint::matches)
                {
                    return 94;
                }
            }
            // Flipping non-selector fixed bits still recognizes the
            // leaf but moves outside the documented encoding pattern.
            for (unsigned bit = 0; bit < 27; ++bit)
            {
                const auto mask = std::uint32_t{1} << bit;
                if ((row.mask & ~decoded.instruction->mask & mask) != 0)
                {
                    const auto raw = row.value ^ mask;
                    if (ee::decode(row.domain,raw).instruction != decoded.instruction ||
                        ee::specified_encoding_fields(*decoded.instruction,raw) != constraint::outside)
                    {
                        return 95;
                    }
                }
            }
        }
        if (row.domain == ee::e_domain::cop2_macro)
        {
            for (unsigned bit = 0; bit < 32; ++bit)
            {
                const auto mask = std::uint32_t{1} << bit;
                if ((row.mask & ~decoded.instruction->mask & mask) != 0)
                {
                    const auto raw = row.value ^ mask;
                    if (ee::decode(row.domain,raw).instruction != decoded.instruction ||
                        ee::specified_encoding_fields(*decoded.instruction,raw) != constraint::outside)
                    {
                        return 102;
                    }
                }
            }
        }
        if (row.name == "iaddi" || row.name == "viaddi")
        {
            const auto operands = ee::instruction_operands(*decoded.instruction);
            bool found = false;
            for (const auto& operand : operands)
            {
                if (operand.kind != ee::e_operand_kind::signed_immediate)
                {
                    continue;
                }
                found = true;
                for (unsigned imm = 0; imm < 32; ++imm)
                {
                    const auto expected = static_cast<std::int64_t>(imm) - (imm >= 16 ? 32 : 0);
                    if (ee::immediate_value(row.value | (imm << 6u), operand) != expected)
                    {
                        return 7;
                    }
                }
            }
            if (!found)
            {
                return 8;
            }
        }
    }

    // Every current VU/COP2 selector has an auditable bit coverage
    // projection, including rows not yet independently reviewed.
    unsigned upper_count = 0, lower_count = 0, macro_count = 0;
    unsigned upper_reviewed = 0, lower_reviewed = 0, macro_reviewed = 0;
    for (const auto& ins : ee::all_instructions())
    {
        const auto coverage = ee::vu_encoding_coverage(ins);
        if (ins.domain == ee::e_domain::r5900)
        {
            if (coverage)
            {
                return 90;
            }
            continue;
        }
        if (!coverage || coverage->selector_mask != ins.mask ||
            (coverage->primary_value & ~coverage->primary_mask) != 0 ||
            (coverage->unclassified_mask | coverage->selector_mask |
             coverage->primary_mask | coverage->operand_mask | coverage->control_mask | coverage->vi_high_mask) != 0xffffffffu ||
            (coverage->unclassified_mask & (coverage->selector_mask |
             coverage->primary_mask | coverage->operand_mask | coverage->control_mask | coverage->vi_high_mask)) != 0)
        {
            return 91;
        }
        if (ins.domain == ee::e_domain::vu_upper)
        {
            ++upper_count;
            upper_reviewed += coverage->primary_opcode_reviewed ? 1u : 0u;
            if (coverage->control_mask != 0xf8000000u ||
                (coverage->primary_mask & 0x06000000u) != 0x06000000u)
            {
                return 92;
            }
        }
        else if (ins.domain == ee::e_domain::vu_lower)
        {
            ++lower_count;
            lower_reviewed += coverage->primary_opcode_reviewed ? 1u : 0u;
        }
        else
        {
            ++macro_count;
            macro_reviewed += coverage->primary_opcode_reviewed ? 1u : 0u;
        }
    }
    if (upper_count != 95 || lower_count != 69 || macro_count != 120 ||
        upper_reviewed != 95 || lower_reviewed != 69 || macro_reviewed != 120)
    {
        return 93;
    }

    for (const auto& ins : ee::all_instructions())
    {
        if (ins.domain != ee::e_domain::vu_lower)
        {
            continue;
        }
        if (ins.name == "ilw" || ins.name == "ilwr")
        {
            for (unsigned mask = 0; mask < 16; ++mask)
            {
                const auto raw = ins.value | (mask << 21u);
                const bool valid = mask == 1 || mask == 2 || mask == 4 || mask == 8;
                if (ee::specified_encoding_fields(ins,raw) != constraint::matches ||
                    ee::specified_vu_operand_fields(ins,raw) !=
                        (valid ? constraint::matches : constraint::outside))
                {
                    return 96;
                }
            }
        }
        if (ins.name == "iaddiu" || ins.name == "isubiu")
        {
            bool found = false;
            for (const auto& operand : ee::instruction_operands(ins))
            {
                if (operand.kind != ee::e_operand_kind::unsigned_immediate)
                {
                    continue;
                }
                found = true;
                for (unsigned imm = 0; imm < 32768u; ++imm)
                {
                    const auto raw = ins.value | (imm & 0x7ffu) | ((imm & 0x7800u) << 10u);
                    if (ee::immediate_value(raw,operand) != imm)
                    {
                        return 97;
                    }
                }
            }
            if (!found)
            {
                return 98;
            }
        }
    }
    // VCALLMS carries all 15 contiguous encoded immediate bits;
    // actual local microprogram address legality is separate.
    const auto call = ee::decode(ee::e_domain::cop2_macro,0x4a000038u);
    if (!call.instruction)
    {
        return 99;
    }
    bool call_imm = false;
    for (const auto& operand : ee::instruction_operands(*call.instruction))
    {
        if (operand.kind != ee::e_operand_kind::unsigned_immediate)
        {
            continue;
        }
        call_imm = true;
        for (unsigned imm = 0; imm < 32768u; ++imm)
        {
            const auto raw = 0x4a000038u | (imm << 6u);
            if (ee::immediate_value(raw,operand) != imm ||
                ee::specified_encoding_fields(*call.instruction,raw) != constraint::matches)
            {
                return 100;
            }
        }
    }
    if (!call_imm)
    {
        return 101;
    }
    // Check every raw VI field, including all 16 unestablished
    // high-bit encodings. Selector recognition stays independent.
    for (const auto& ins : ee::all_instructions())
    {
        if (ins.domain == ee::e_domain::r5900)
        {
            continue;
        }
        const auto coverage = ee::vu_encoding_coverage(ins);
        if (!coverage || !coverage->primary_opcode_reviewed || coverage->unclassified_mask != 0 ||
            (coverage->selector_mask & ~coverage->primary_mask) != 0 ||
            (coverage->primary_mask & (coverage->operand_mask | coverage->control_mask | coverage->vi_high_mask)) != 0 ||
            (coverage->operand_mask & (coverage->control_mask | coverage->vi_high_mask)) != 0 ||
            (coverage->control_mask & coverage->vi_high_mask) != 0)
        {
            return 103;
        }
        const auto canonical = ee::audit_vu_encoding(ins.domain,coverage->primary_value,ee::e_vu_unit::vu1);
        if (canonical.fixed_fields != constraint::matches ||
            canonical.vi_range == constraint::outside ||
            canonical.raw_vi_high_bits != 0 ||
            (ins.domain == ee::e_domain::cop2_macro && canonical.unit != constraint::outside))
        {
            return 104;
        }
        // Exhaustively project variable destination and scalar component
        // fields and all VF register values (including VF31).
        if (ins.destination_mask)
        {
            for (unsigned lanes = 0; lanes < 16; ++lanes)
            {
                const auto raw = coverage->primary_value | (lanes << 21u);
                if (ee::vu_destination_mask(raw,ins) != lanes ||
                    ee::specified_encoding_fields(ins,raw) != constraint::matches)
                {
                    return 107;
                }
            }
        }
        for (const auto& operand : ee::instruction_operands(ins))
        {
            if (operand.kind == ee::e_operand_kind::vf)
            {
                for (unsigned reg = 0; reg < 32; ++reg)
                {
                    const auto raw = coverage->primary_value | (reg << operand.first.lsb);
                    if (ee::extract_operand(raw,operand) != reg ||
                        ee::specified_encoding_fields(ins,raw) != constraint::matches)
                    {
                        return 108;
                    }
                }
            }
            if (operand.component_bits.width == 2)
            {
                for (unsigned lane = 0; lane < 4; ++lane)
                {
                    const auto raw = coverage->primary_value | (lane << operand.component_bits.lsb);
                    if (ee::operand_component(raw,operand) != "xyzw"[lane] ||
                        ee::specified_encoding_fields(ins,raw) != constraint::matches)
                    {
                        return 109;
                    }
                }
            }
            if (operand.kind != ee::e_operand_kind::vi || operand.name == "vi1")
            {
                continue;
            }
            for (unsigned raw_reg = 0; raw_reg < 32; ++raw_reg)
            {
                const auto raw = coverage->primary_value | (raw_reg << operand.first.lsb);
                const auto observed = ee::audit_vu_encoding(ins.domain,raw,ee::e_vu_unit::vu0);
                if (observed.decoded.instruction != &ins ||
                    observed.vi_range != (raw_reg < 16 ? constraint::matches : constraint::outside) ||
                    (observed.raw_vi_high_bits != 0) != (raw_reg >= 16))
                {
                    return 105;
                }
            }
        }
    }
    for (unsigned flags = 0; flags < 32; ++flags)
    {
        for (unsigned reserved = 0; reserved < 4; ++reserved)
        {
            const auto upper = 0x2ffu | (flags << 27u) | (reserved << 25u);
            const auto control = ee::specified_vu_pair_control(upper);
            if (control.literal != ((flags & 16u) != 0) ||
                control.end != ((flags & 8u) != 0) ||
                control.macro_release != ((flags & 4u) != 0) ||
                control.debug_break != ((flags & 2u) != 0) ||
                control.debug_halt != ((flags & 1u) != 0) ||
                control.reserved_zero != (reserved == 0) ||
                (ee::decode_vu_pair(0xffffffffu,upper).lower.status == ee::e_selector_status::literal) != control.literal)
            {
                return 106;
            }
        }
    }
    unsigned legal_sizes = 0;
    for (std::uint32_t mask = 0; mask <= 0xfffu; ++mask)
    {
        const auto bytes = ee::specified_tlb_page_bytes(mask);
        std::uint32_t expected = 0;
        for (std::uint32_t size = 4096; size <= 16777216; size *= 4u)
        {
            if (mask == size / 4096u - 1u)
            {
                expected = size;
            }
        }
        if (bytes != expected)
        {
            return 9;
        }
        if (bytes != 0)
        {
            ++legal_sizes;
        }
    }
    if (legal_sizes != 7 || ee::specified_tlb_page_bytes(0x1000u) != 0)
    {
        return 10;
    }
    for (unsigned c = 0; c < 9; ++c)
    {
        if (ee::specified_tlb_cache_mode(c) !=
            (c == 2 || c == 3 || c == 7 ? constraint::matches : constraint::outside))
        {
            return 11;
        }
    }
    for (std::uint32_t lo0 = 0; lo0 < 8; ++lo0)
    {
        for (std::uint32_t lo1 = 0; lo1 < 8; ++lo1)
        {
            const auto expected = (lo0 / 2u == lo1 / 2u)
                ? constraint::matches : constraint::outside;
            if (ee::specified_tlb_global(lo0, lo1) !=
                    (lo0 % 2u == 1u && lo1 % 2u == 1u) ||
                ee::specified_spram_mapping(0x10000u, 0, lo0, lo1) !=
                    constraint::no_observation ||
                ee::specified_spram_mapping(0x10000u, 0, 0x80000000u | lo0, lo1) !=
                    expected)
            {
                return 12;
            }
        }
    }
    if (ee::specified_spram_mapping(0x12000u, 0, 0x80000006u, 6u) != constraint::outside ||
        ee::specified_spram_mapping(0x10000u, 3, 0x80000006u, 6u) != constraint::outside ||
        ee::specified_spram_mapping(0xffffc000u, 0, 0x83fffffeu, 6u) != constraint::matches)
    {
        return 13;
    }
    for (unsigned reg = 0; reg < 32; ++reg)
    {
        for (unsigned pending = 0; pending < 16; ++pending)
        {
            for (unsigned read = 0; read < 16; ++read)
            {
                bool expected = false;
                for (unsigned lane = 1; lane <= 8; lane *= 2)
                {
                    if (reg != 0 && (pending & lane) != 0 && (read & lane) != 0)
                    {
                        expected = true;
                    }
                }
                if (ee::specified_vu_micro_vf_read_stall(reg, pending, read) != expected)
                {
                    return 14;
                }
            }
        }
    }
    using source = ee::e_spec_vu_write_source;
    constexpr source expected_writers[] =
    {
        source::none, source::lower, source::upper, source::upper,
        source::cop2_transfer, source::cop2_transfer,
        source::cop2_transfer, source::cop2_transfer
    };
    for (unsigned bits = 0; bits < 8; ++bits)
    {
        if (ee::specified_vu_write_source((bits & 1u) != 0,
                (bits & 2u) != 0, (bits & 4u) != 0) != expected_writers[bits])
        {
            return 15;
        }
    }
    // Disjoint x/w lanes do not create a VF read hazard, but simultaneous
    // writes to one register still select the upper result.
    if (ee::specified_vu_micro_vf_read_stall(1, 8, 1) ||
        ee::specified_vu_write_source(true, true, false) != source::upper)
    {
        return 16;
    }
    // All combinations of IE, EXL, ERL, EIE and eight IM/IP bits.
    for (unsigned gate = 0; gate < 16; ++gate)
    {
        for (unsigned im = 0; im < 256; ++im)
        {
            for (unsigned ip = 0; ip < 256; ++ip)
            {
                const auto status = (gate & 7u) | ((gate & 8u) << 13u) | (im << 8u);
                const auto expected = gate == 9u ? ((im & ip & 0x8cu) << 8u) : 0u;
                if (ee::specified_pending_irq(status, ip << 8u) != expected)
                {
                    return 17;
                }
            }
        }
    }
    using mode = ee::e_spec_ee_mode;
    constexpr mode modes[] = {mode::kernel, mode::supervisor, mode::user, mode::reserved};
    for (unsigned ksu = 0; ksu < 4; ++ksu)
    {
        for (unsigned levels = 0; levels < 4; ++levels)
        {
            for (unsigned edi = 0; edi < 2; ++edi)
            {
                const auto status = (ksu << 3u) | (levels << 1u) | (edi << 17u);
                const bool permitted = edi != 0 || ksu == 0 || levels != 0;
                if (ee::specified_ee_mode(status) != (levels != 0 ? mode::kernel : modes[ksu]) ||
                    ee::specified_ei_di(status, true) != (permitted ? status | 0x10000u : status) ||
                    ee::specified_ei_di(status | 0x10000u, false) !=
                        (permitted ? status : status | 0x10000u))
                {
                    return 18;
                }
            }
        }
    }
    using vec = ee::e_spec_exception_vector;
    for (unsigned flags = 0; flags < 8; ++flags)
    {
        const bool bev = (flags & 1u) != 0;
        const bool dev = (flags & 2u) != 0;
        const bool exl = (flags & 4u) != 0;
        const auto status = (bev ? 0x400000u : 0u) | (dev ? 0x800000u : 0u) | (exl ? 2u : 0u);
        if (ee::specified_exception_vector(vec::refill, status) !=
                (exl ? (bev ? 0xbfc00380u : 0x80000180u) : (bev ? 0xbfc00200u : 0x80000000u)) ||
            ee::specified_exception_vector(vec::common, status) != (bev ? 0xbfc00380u : 0x80000180u) ||
            ee::specified_exception_vector(vec::interrupt, status) != (bev ? 0xbfc00400u : 0x80000200u) ||
            ee::specified_exception_vector(vec::counter, status) != (dev ? 0xbfc00280u : 0x80000080u) ||
            ee::specified_exception_vector(vec::debug, status) != (dev ? 0xbfc00300u : 0x80000100u) ||
            ee::specified_exception_vector(vec::reset_nmi, status) != 0xbfc00000u)
        {
            return 19;
        }
        for (unsigned delay = 0; delay < 2; ++delay)
        {
            for (unsigned old_bd = 0; old_bd < 2; ++old_bd)
            {
                const auto restart = ee::specified_level1_restart(status, 0, delay != 0, 0x1234u, old_bd != 0);
                if (restart.address != (exl ? 0x1234u : (delay != 0 ? 0xfffffffcu : 0u)) ||
                    restart.delay != (exl ? old_bd != 0 : delay != 0))
                {
                    return 20;
                }
            }
        }
    }
    for (unsigned levels = 0; levels < 4; ++levels)
    {
        const auto status = 0x00410001u | (levels << 1u);
        const auto result = ee::specified_eret(status, 0x1234u, 0x5678u);
        const bool erl = (levels & 2u) != 0;
        if (result.pc != (erl ? 0x5678u : 0x1234u) ||
            result.status != (status & ~(erl ? 4u : 2u)))
        {
            return 21;
        }
    }
    for (unsigned bit = 0; bit < 32; ++bit)
    {
        const auto raw = std::uint32_t{1} << bit;
        const auto peer = ee::observe_cfc1(31, 1, raw, 0);
        if (!peer || *peer != ee::specified_fcr31_readback(raw))
        {
            return 22;
        }
    }
    for (unsigned revision = 0; revision < 256; ++revision)
    {
        if (ee::specified_fcr0(static_cast<std::uint8_t>(revision)) != 0x2e00u + revision)
        {
            return 23;
        }
    }
    for (unsigned old = 0; old < 16; ++old)
    {
        for (unsigned affected = 0; affected < 16; ++affected)
        {
            for (unsigned raised = 0; raised < 16; ++raised)
            {
                const auto previous = 0x00800000u | (old << 14u) | (old << 3u);
                const auto next = ee::specified_fpu_flags(previous, affected << 14u, raised << 14u);
                const auto expected = 0x01800001u | (((old & ~affected) | (raised & affected)) << 14u) |
                    ((old | (raised & affected)) << 3u);
                if (next != expected)
                {
                    return 24;
                }
            }
        }
    }
    constexpr std::uint32_t conversion_cases[][2] =
    {
        {0u, 0u}, {0x807fffffu, 0u}, {0x3f7fffffu, 0u},
        {0x3fc00000u, 1u}, {0xbfc00000u, 0xffffffffu},
        {0x40000000u, 2u}, {0xc0200000u, 0xfffffffeu},
        {0x4effffffu, 0x7fffff80u}, {0xceffffffu, 0x80000080u},
        {0x4f000000u, 0x7fffffffu}, {0xcf000000u, 0x80000000u},
        {0x7fffffffu, 0x7fffffffu}, {0xffffffffu, 0x80000000u}
    };
    for (const auto& row : conversion_cases)
    {
        if (ee::specified_cvt_w_s(row[0]) != row[1])
        {
            return 25;
        }
    }
    constexpr std::uint32_t operands[] =
    {
        0u, 0x80000000u, 0x007fffffu, 0x807fffffu,
        0x3f800000u, 0xbf800000u, 0x7fffffffu, 0xffffffffu
    };
    for (unsigned s = 0; s < 8; ++s)
    {
        for (unsigned t = 0; t < 8; ++t)
        {
            const auto result = ee::specified_div_zero(operands[s], operands[t], 0x00030000u);
            if (result.has_value() != (t < 4))
            {
                return 26;
            }
            if (result)
            {
                const auto expected_bits = ((s % 2u) == (t % 2u)) ? 0x7fffffffu : 0xffffffffu;
                const auto expected_flags = s < 4 ? 0x01020041u : 0x01010021u;
                if (result->bits != expected_bits || result->fcr31 != expected_flags)
                {
                    return 27;
                }
            }
        }
    }
    using fault = ee::e_spec_address_fault;
    constexpr fault kinds[] = {fault::refill, fault::invalid, fault::modified, fault::address_error};
    for (unsigned index = 0; index < 4; ++index)
    {
        for (unsigned store = 0; store < 2; ++store)
        {
            for (unsigned bit = 0; bit < 32; ++bit)
            {
                const auto address = std::uint32_t{1} << bit;
                const auto result = ee::specified_address_fault(kinds[index], store != 0,
                    address, 0xffffffffu, 0xabu);
                if (result.has_value() != (index != 2 || store != 0))
                {
                    return 28;
                }
                if (!result)
                {
                    continue;
                }
                const auto expected_code = index == 2 ? 1u : index == 3 ? 4u + store : 2u + store;
                if (result->exception_code != expected_code || result->bad_vaddr != address ||
                    result->vector != (index == 0 ? vec::refill : vec::common) ||
                    result->context.has_value() != (index != 3) ||
                    result->entry_hi.has_value() != (index != 3))
                {
                    return 29;
                }
                if (index != 3)
                {
                    const auto vpn2 = address / 8192u;
                    if (*result->context != 0xff800000u + vpn2 * 16u ||
                        *result->entry_hi != vpn2 * 8192u + 0xabu)
                    {
                        return 30;
                    }
                }
            }
        }
    }
    for (unsigned bit = 0; bit < 32; ++bit)
    {
        const auto raw = std::uint32_t{1} << bit;
        for (unsigned delay = 0; delay < 2; ++delay)
        {
            const auto result = ee::specified_nmi(raw, raw, 0, delay != 0);
            if (result.has_value() != (bit != 2))
            {
                return 31;
            }
            if (result && (result->pc != 0xbfc00000u ||
                result->status != (raw | 0x00400004u) ||
                result->cause != ((raw & ~0x40070000u) | 0x10000u |
                    (delay != 0 ? 0x40000000u : 0u)) ||
                result->error_epc != (delay != 0 ? 0xfffffffcu : 0u)))
            {
                return 32;
            }
        }
    }
    using compare = ee::e_spec_fpu_compare;
    constexpr compare comparisons[] = {compare::always_false, compare::equal,
        compare::less, compare::less_equal};
    // Strictly ordered groups, including exponent-255 finite magnitudes
    // and four encodings of the same zero value.
    constexpr std::uint32_t values[] = {0xffffffffu, 0xff800000u, 0xbf800000u,
        0x80800000u, 0x807fffffu, 0x80000000u, 0u, 0x007fffffu,
        0x00800000u, 0x3f800000u, 0x7f800000u, 0x7fffffffu};
    constexpr unsigned ranks[] = {0, 1, 2, 3, 4, 4, 4, 4, 5, 6, 7, 8};
    for (unsigned i = 0; i < 12; ++i)
    {
        for (unsigned j = 0; j < 12; ++j)
        {
            const bool expected[] = {false, ranks[i] == ranks[j],
                ranks[i] < ranks[j], ranks[i] <= ranks[j]};
            for (unsigned op = 0; op < 4; ++op)
            {
                for (unsigned old = 0; old < 2; ++old)
                {
                    const auto result = ee::specified_fpu_compare(comparisons[op],
                        values[i], values[j], 0x0103c079u | (old << 23u));
                    if (!result || *result !=
                        (0x0103c079u | (expected[op] ? 0x00800000u : 0u)))
                    {
                        return 33;
                    }
                }
            }
        }
    }
    unsigned forbidden_count = 0;
    unsigned fdiv_count = 0;
    unsigned flag_check_count = 0;
    for (const auto& instruction : ee::all_instructions())
    {
        if (instruction.domain != ee::e_domain::vu_lower)
        {
            continue;
        }
        if (ee::specified_vu_e_delay(instruction, true) == constraint::outside)
        {
            ++forbidden_count;
            if (ee::specified_vu_e_delay(instruction, false) != constraint::matches)
            {
                return 34;
            }
        }
        const auto name = instruction.name;
        const auto spacing = ee::specified_vu_fdiv_spacing(instruction);
        const bool fdiv = name == "div" || name == "sqrt" || name == "rsqrt";
        if (spacing.has_value() != fdiv || (spacing && *spacing != (name == "rsqrt" ? 13u : 7u)))
        {
            return 35;
        }
        fdiv_count += fdiv ? 1u : 0u;
        for (unsigned remaining = 0; remaining <= 13; ++remaining)
        {
            if (ee::specified_vu_q_stall(instruction, remaining) !=
                (fdiv || name == "waitq" ? remaining : 0u))
            {
                return 36;
            }
        }
        if (ee::specified_vu_branch_operand_gap(instruction) == 0)
        {
            ++flag_check_count;
        }
    }
    if (forbidden_count != 23u || fdiv_count != 3u || flag_check_count != 10u)
    {
        return 37;
    }
    using bank = ee::e_spec_vu_reg_bank;
    constexpr bank banks[] = {bank::vf, bank::vi};
    for (unsigned p = 0; p < 2; ++p)
    {
        for (unsigned n = 0; n < 2; ++n)
        {
            for (unsigned a = 0; a < 33; ++a)
            {
                for (unsigned b = 0; b < 33; ++b)
                {
                    const bool expected = a != 0 && a == b &&
                        a < (p == 0 ? 32u : 16u) && b < (n == 0 ? 32u : 16u);
                    if (ee::specified_vu_macro_register_hazard(banks[p], a, banks[n], b) != expected)
                    {
                        return 38;
                    }
                }
            }
        }
    }
    unsigned efu_count = 0;
    unsigned macro_q_count = 0;
    for (const auto& instruction : ee::all_instructions())
    {
        const auto name = instruction.name;
        const bool efu = ee::specified_vu_efu_operation(instruction);
        const bool macro = instruction.domain == ee::e_domain::cop2_macro;
        const bool macro_q = macro && (name == "vdiv" || name == "vsqrt" ||
            name == "vrsqrt" || name == "vwaitq");
        efu_count += efu ? 1u : 0u;
        macro_q_count += macro_q ? 1u : 0u;
        for (unsigned remaining = 0; remaining <= 55; ++remaining)
        {
            const auto stall = ee::specified_vu_macro_q_stall(instruction, remaining);
            if (stall.has_value() != macro || (stall && *stall != (macro_q ? remaining : 0u)))
            {
                return 39;
            }
            const auto p = ee::specified_vu_p_stall(instruction, ee::e_vu_unit::vu1, remaining);
            const bool waitp = instruction.domain == ee::e_domain::vu_lower && name == "waitp";
            const bool mfp = instruction.domain == ee::e_domain::vu_lower && name == "mfp";
            if (ee::specified_vu_p_stall(instruction, ee::e_vu_unit::vu0, remaining) ||
                p.has_value() != (efu || waitp || mfp) ||
                (p && *p != (mfp || remaining == 0 ? 0u : remaining - 1u)))
            {
                return 40;
            }
        }
    }
    if (efu_count != 13u || macro_q_count != 4u)
    {
        return 41;
    }
    using gate = ee::e_spec_vu_transfer_gate;
    for (unsigned bits = 0; bits < 16; ++bits)
    {
        const bool to_vu = (bits & 1u) != 0;
        const bool interlocked = (bits & 2u) != 0;
        const bool active = (bits & 4u) != 0;
        const bool release = (bits & 8u) != 0;
        const auto expected = !interlocked || !active ? gate::available :
            !to_vu ? gate::wait_completion :
            release ? gate::available : gate::wait_m_release;
        if (ee::specified_vu0_transfer_gate(to_vu, interlocked, active, release) != expected)
        {
            return 42;
        }
    }
    using access = ee::e_spec_vu_control_access;
    for (unsigned index = 0; index < 33; ++index)
    {
        for (unsigned state = 0; state < 4; ++state)
        {
            const bool active0 = (state & 1u) != 0;
            const bool active1 = (state & 2u) != 0;
            const bool readable = index == 16 || index == 17 || index == 18 ||
                index == 27 || index == 28 || index == 29 ||
                (!active0 && (index == 20 || index == 21 || index == 22 || index == 26));
            const bool writable = index == 16 || index == 18 || index == 27 || index == 28 ||
                (!active0 && (index == 20 || index == 21 || index == 22)) || index == 31;
            const bool timing = active0 && index >= 16 && index <= 18;
            const auto read = !readable ? access::outside :
                timing ? access::timing_sensitive : access::available;
            const auto write = !writable ? access::outside :
                index == 31 && active1 ? access::ignored :
                timing ? access::timing_sensitive : access::available;
            if (ee::specified_vu_control_access(index, false, active0, active1) != read ||
                ee::specified_vu_control_access(index, true, active0, active1) != write)
            {
                return 43;
            }
        }
    }
    constexpr std::uint32_t masks[] = {0xfffu, 0xffffu, 0xffffffu, 0u, 0x7fffffu,
        0xffffffffu, 0xffffffffu, 0u, 0u, 0u, 0xffffu, 0xffffu, 0xc0cu,
        0x7fafu, 0u, 0u};
    for (unsigned i = 0; i < 16; ++i)
    {
        const auto mask = ee::specified_vu_control_read_mask(i + 16);
        if (mask.has_value() != (masks[i] != 0) || (mask && *mask != masks[i]))
        {
            return 44;
        }
    }
    for (unsigned raw = 0; raw < 4096; ++raw)
    {
        const auto commands = ee::specified_vu_fbrst(raw);
        if (commands.force_break0 != (raw % 2u == 1u) ||
            commands.reset0 != (raw / 2u % 2u == 1u) ||
            commands.force_break1 != (raw / 256u % 2u == 1u) ||
            commands.reset1 != (raw / 512u % 2u == 1u) ||
            commands.enable_readback != ((raw / 4u % 4u) * 4u + (raw / 1024u) * 1024u) ||
            ee::specified_vu_status_write(0xfffu, raw) != (raw / 64u * 64u + 63u))
        {
            return 45;
        }
    }
    for (unsigned raw = 0; raw <= 65536u; ++raw)
    {
        const auto vu0 = ee::specified_vu_cmsar_address(ee::e_vu_unit::vu0, raw);
        const auto vu1 = ee::specified_vu_cmsar_address(ee::e_vu_unit::vu1, raw);
        if (vu0.has_value() != (raw < 512u) || (vu0 && *vu0 != raw * 8u) ||
            vu1.has_value() != (raw < 16384u && raw % 8u == 0) || (vu1 && *vu1 != raw))
        {
            return 46;
        }
    }
    using segment = ee::e_spec_segment;
    for (unsigned ksu = 0; ksu < 4; ++ksu)
    {
        for (unsigned level = 0; level < 4; ++level)
        {
            for (unsigned region = 0; region < 8; ++region)
            {
                const auto address = region * 0x20000000u + 0x123456u;
                const auto status = (ksu << 3u) | (level << 1u);
                const unsigned effective = level != 0 ? 0u : ksu;
                const auto expected = effective == 3 ? segment::unspecified :
                    effective == 2 && region >= 4 ? segment::address_error :
                    effective == 1 && region >= 4 && region != 6 ? segment::address_error :
                    effective == 0 && region == 4 ? segment::direct_config :
                    effective == 0 && (region == 5 || (region < 4 && (level & 2u) != 0))
                        ? segment::direct_uncached : segment::mapped;
                const auto result = ee::specified_ee_segment(status, address);
                const bool direct = expected == segment::direct_config || expected == segment::direct_uncached;
                if (result.kind != expected || result.physical.has_value() != direct ||
                    (result.physical && *result.physical != (region < 4u ? address : 0x123456u)))
                {
                    return 47;
                }
            }
        }
    }
    using lookup = ee::e_spec_tlb_result;
    for (unsigned size = 0; size < 7; ++size)
    {
        const auto page = 4096u << (2u * size);
        const auto mask = (page / 4096u) - 1u;
        for (unsigned flags = 0; flags < 8; ++flags)
        {
            for (unsigned half = 0; half < 2; ++half)
            {
                for (unsigned write = 0; write < 2; ++write)
                {
                    for (unsigned aid = 0; aid < 2; ++aid)
                    {
                        const std::uint32_t frames[] = {0x10000000u, 0x20000000u};
                        const ee::s_spec_tlb_entry entry{0x40000012u,
                            (frames[0] >> 6u) | 0x18u | flags,
                            (frames[1] >> 6u) | 0x10u | flags, mask};
                        const auto address = 0x40000000u + half * page + page - 1u;
                        const auto result = ee::specified_ordinary_tlb_lookup(
                            std::span(&entry, 1), address, aid == 0 ? 0x12u : 0x13u, write != 0);
                        const auto expected = aid != 0 && (flags & 1u) == 0 ? lookup::refill :
                            (flags & 2u) == 0 ? lookup::invalid :
                            write != 0 && (flags & 4u) == 0 ? lookup::modified : lookup::translated;
                        if (result.kind != expected ||
                            result.entry.has_value() != (expected != lookup::refill) ||
                            result.physical.has_value() != (expected == lookup::translated) ||
                            result.cache_mode.has_value() != (expected == lookup::translated) ||
                            (result.physical && *result.physical != frames[half] + page - 1u) ||
                            (result.cache_mode && *result.cache_mode != (half == 0 ? 3u : 2u)))
                        {
                            return 48;
                        }
                    }
                }
            }
        }
    }
    const ee::s_spec_tlb_entry entry{0x40000012u, 0x1fu, 0x1eu, 0u};
    const std::array duplicate{entry, entry};
    auto unsupported = entry;
    unsupported.mask = 1;
    auto scratch = entry;
    scratch.entry_lo0 |= 0x80000000u;
    auto reserved_cache = entry;
    reserved_cache.entry_lo0 &= ~0x38u;
    if (ee::specified_ordinary_tlb_lookup(duplicate, 0x40000000u, 0x12u, false).kind != lookup::multiple ||
        ee::specified_ordinary_tlb_lookup(std::span(&entry, 1), 0x40000000u, 0x13u, false).kind != lookup::refill ||
        ee::specified_ordinary_tlb_lookup(std::span(&entry, 1), 0x40002000u, 0x12u, false).kind != lookup::refill ||
        ee::specified_ordinary_tlb_lookup(std::span(&unsupported, 1), 0, 0, false).kind != lookup::unspecified ||
        ee::specified_ordinary_tlb_lookup(std::span(&scratch, 1), 0, 0, false).kind != lookup::unspecified ||
        ee::specified_ordinary_tlb_lookup(std::span(&reserved_cache, 1), 0x40000000u, 0x12u, false).kind != lookup::unspecified ||
        ee::specified_ordinary_tlb_lookup({}, 0, 0, false).kind != lookup::refill)
    {
        return 49;
    }
    using spr = ee::e_spec_spram_result;
    for (unsigned flags = 0; flags < 8; ++flags)
    {
        for (unsigned aid = 0; aid < 2; ++aid)
        {
            for (unsigned store = 0; store < 2; ++store)
            {
                const ee::s_spec_tlb_entry entry_spr{0x70000012u,
                    0x80000018u | flags, 0x00000018u | flags, 0};
                for (unsigned offset = 0; offset < 16384u; ++offset)
                {
                    const auto result = ee::specified_spram_lookup(entry_spr,
                        0x70000000u + offset, aid == 0 ? 0x12u : 0x13u, store != 0);
                    const auto expected = aid != 0 && (flags & 1u) == 0 ? spr::miss :
                        (flags & 2u) == 0 ? spr::invalid :
                        store != 0 && (flags & 4u) == 0 ? spr::modified : spr::translated;
                    if (result.kind != expected || result.offset.has_value() != (expected == spr::translated) ||
                        (result.offset && *result.offset != offset))
                    {
                        return 50;
                    }
                }
                if (ee::specified_spram_lookup(entry_spr, 0x70004000u, 0x12u, false).kind != spr::miss)
                {
                    return 51;
                }
            }
        }
    }
    const ee::s_spec_tlb_entry bad_spr{0x70002012u, 0x8000001eu, 0x1eu, 0};
    if (ee::specified_spram_lookup(bad_spr, 0x70002000u, 0x12u, false).kind != spr::unspecified)
    {
        return 52;
    }
    for (unsigned wired = 0; wired <= 48u; ++wired)
    {
        if (ee::specified_tlb_random_after_wired_write(wired).has_value() != (wired < 48u))
        {
            return 53;
        }
        for (unsigned random = 0; random <= 48u; ++random)
        {
            auto expected = random;
            for (unsigned cycles = 0; cycles <= 96u; ++cycles)
            {
                const auto result = ee::specified_tlb_random_advance(wired, random, cycles);
                const bool valid = wired <= random && random < 48u;
                if (result.has_value() != valid || (result && *result != expected))
                {
                    return 54;
                }
                expected = expected == wired ? 47u : expected - 1u;
            }
        }
    }
    using trans = ee::e_spec_translation;
    using table_status = ee::e_spec_tlb_table_status;
    // A full 32 KiB region: scratchpad first half, two ordinary
    // 4 KiB pairs in the neighbouring half, as in section 5.2.5.
    constexpr ee::s_spec_tlb_entry spr_entry{0x10012u, 0x8000001fu, 0x1fu, 0};
    constexpr ee::s_spec_tlb_entry pair1{0x14012u, 0x4001fu, 0x4401fu, 0};
    constexpr ee::s_spec_tlb_entry pair2{0x16012u, 0x4801fu, 0x4c01fu, 0};
    constexpr std::array mixed{spr_entry, pair1, pair2};
    if (ee::specified_tlb_table_status(mixed) != table_status::supported)
    {
        return 55;
    }
    for (unsigned offset = 0; offset < 32768u; ++offset)
    {
        for (unsigned store = 0; store < 2; ++store)
        {
            const auto result = ee::specified_ee_translate(0x10u, 3u, mixed, 0x10000u + offset, 0x77u, store != 0);
            const bool is_spr = offset < 16384u;
            const unsigned page_index = offset / 4096u;
            // PFNs in this fixture start at 0x01000000, with 1 MiB spacing.
            const auto expected_frame = 0x01000000u + (page_index - 4u) * 0x100000u + offset % 4096u;
            if (result.kind != (is_spr ? trans::scratchpad : trans::main_memory) ||
                result.entry != (is_spr ? 0u : 1u + (offset - 16384u) / 8192u) ||
                result.physical.has_value() == is_spr ||
                result.scratch_offset.has_value() != is_spr ||
                (result.physical && *result.physical != expected_frame) ||
                (result.scratch_offset && *result.scratch_offset != offset) ||
                result.cache_mode != (is_spr ? 2u : 3u) ||
                ee::specified_translation_fault(result, store != 0, 0x10000u + offset, 0, 0x77u))
            {
                return 56;
            }
        }
    }
    constexpr ee::s_spec_tlb_entry large{0x10012u, 0x1eu, 0x1eu, 3};
    constexpr std::array conflict{spr_entry, large};
    if (ee::specified_tlb_table_status(conflict) != table_status::overlapping ||
        ee::specified_ee_translate(0, 3, conflict, 0x10000u, 0x12u, false).kind != trans::multiple ||
        ee::specified_ee_translate(0, 3, mixed, 0x80001234u, 0, false).physical != 0x1234u ||
        ee::specified_ee_translate(0, 3, mixed, 0xa0001234u, 0, false).cache_mode != 2u ||
        ee::specified_ee_translate(0, 0, mixed, 0x80001234u, 0, false).cache_mode != 0u ||
        ee::specified_ee_translate(0, 1, mixed, 0x80001234u, 0, false).kind != trans::unspecified ||
        ee::specified_ee_translate(4, 3, mixed, 0x10000u, 0, false).physical != 0x10000u)
    {
        return 57;
    }
    auto non_global = spr_entry;
    non_global.entry_lo0 &= ~1u;
    auto other = large;
    other.entry_hi = 0x10034u;
    const std::array separate_asids{non_global, other};
    if (ee::specified_tlb_table_status(separate_asids) != table_status::supported ||
        ee::specified_ee_translate(0, 3, separate_asids, 0x10000u, 0x12u, false).kind != trans::scratchpad ||
        ee::specified_ee_translate(0, 3, separate_asids, 0x10000u, 0x34u, false).kind != trans::main_memory)
    {
        return 58;
    }
    auto invalid_entry = pair1;
    invalid_entry.entry_lo0 &= ~2u;
    auto clean_entry = pair1;
    clean_entry.entry_lo0 &= ~4u;
    const auto invalid_translation = ee::specified_ee_translate(0, 3, std::span(&invalid_entry, 1), 0x14000u, 0, true);
    const auto modified_translation = ee::specified_ee_translate(0, 3, std::span(&clean_entry, 1), 0x14000u, 0, true);
    const auto refill_translation = ee::specified_ee_translate(0, 3, mixed, 0x20000u, 0, true);
    const auto privilege_translation = ee::specified_ee_translate(0x10u, 3, mixed, 0x80000000u, 0, true);
    const std::array faults{invalid_translation, modified_translation, refill_translation, privilege_translation};
    constexpr unsigned codes[]{3, 1, 3, 5};
    constexpr trans fault_kinds[]{trans::invalid, trans::modified, trans::refill, trans::address_error};
    for (unsigned i = 0; i < faults.size(); ++i)
    {
        const auto fault = ee::specified_translation_fault(faults[i], true, 0x14000u, 0x80000000u, 0);
        if (faults[i].kind != fault_kinds[i] || !fault || fault->exception_code != codes[i] ||
            fault->vector != (i == 2 ? ee::e_spec_exception_vector::refill : ee::e_spec_exception_vector::common))
        {
            return 59;
        }
    }
    using level2 = ee::e_spec_level2_event;
    constexpr level2 events[]{level2::nmi, level2::counter, level2::debug};
    for (unsigned state = 0; state < 16; ++state)
    {
        for (unsigned delay = 0; delay < 2; ++delay)
        {
            const auto raw_status = ((state & 1u) << 1u) | ((state & 2u) << 1u) |
                ((state & 4u) << 20u) | ((state & 8u) << 20u);
            const ee::s_spec_exception_state initial{0x1004u, raw_status, 0xa5a5a5a5u, 0x2000u, 0x3000u};
            for (unsigned event = 0; event < 3; ++event)
            {
                const auto actual = ee::specified_level2_entry(initial, events[event], delay != 0);
                if (actual.has_value() != ((state & 2u) == 0))
                {
                    return 60;
                }
                if (actual)
                {
                    const auto expected_pc = event == 0 ? 0xbfc00000u :
                        ((state & 8u) != 0 ? 0xbfc00200u : 0x80000000u) + event * 128u;
                    if (actual->pc != expected_pc || actual->epc != initial.epc ||
                        actual->error_epc != (delay != 0 ? 0x1000u : 0x1004u) ||
                        actual->status != (raw_status | 4u | (event == 0 ? 0x00400000u : 0u)) ||
                        actual->cause != ((initial.cause & ~0x40070000u) |
                            ((event + 1u) << 16u) | (delay << 30u)))
                    {
                        return 61;
                    }
                }
            }
            const auto actual = ee::specified_level1_entry(initial, 2u,
                ee::e_spec_exception_vector::refill, delay != 0);
            const auto expected_pc = ((state & 4u) != 0 ? 0xbfc00200u : 0x80000000u) +
                ((state & 1u) != 0 ? 0x180u : 0u);
            if (!actual || actual->pc != expected_pc || actual->status != (raw_status | 2u) ||
                actual->epc != ((state & 1u) != 0 ? initial.epc : delay != 0 ? 0x1000u : 0x1004u) ||
                actual->error_epc != initial.error_epc)
            {
                return 62;
            }
        }
    }
    for (unsigned counter = 0; counter < 2; ++counter)
    {
        const unsigned shift = counter * 10u;
        for (unsigned mode = 0; mode < 4; ++mode)
        {
            const auto raw_status = mode == 0 ? 2u : (mode - 1u) << 3u;
            for (unsigned enables = 0; enables < 16; ++enables)
            {
                for (unsigned state = 0; state < 4; ++state)
                {
                    const auto control = ((enables << 1u) | (1u << 5u)) << shift |
                        ((state & 1u) << 31u);
                    const auto status = raw_status | ((state & 2u) << 1u);
                    const bool expected = state == 1u && ((enables >> mode) & 1u) != 0;
                    if (ee::specified_pcr_event_enabled(counter, control, status, 1u) != expected ||
                        ee::specified_pcr_step(counter, control, status, 1u, 0x7fffffffu) !=
                            (expected ? 0x80000000u : 0x7fffffffu))
                    {
                        return 63;
                    }
                }
            }
        }
    }
    for (unsigned bits = 0; bits < 16; ++bits)
    {
        if (ee::specified_pcr_exception_pending((bits & 1u) << 31u, (bits & 2u) << 1u,
            (bits & 4u) << 29u, (bits & 8u) << 28u) !=
            ((bits & 3u) == 1u && (bits & 12u) != 0))
        {
            return 64;
        }
    }
    if (ee::specified_pcr_event_enabled(0, 0, 0, 0) ||
        ee::specified_pcr_event_enabled(1, 0x80000000u | (16u << 15u), 0, 16u) != false ||
        ee::specified_pcr_step(0, 0x80000024u, 0, 1, 0x80000000u) ||
        ee::specified_reset.status.value != 0x00400004u ||
        ee::specified_reset.random != 47u || ee::specified_reset.wired != 0u)
    {
        return 65;
    }
    return 0;
}
