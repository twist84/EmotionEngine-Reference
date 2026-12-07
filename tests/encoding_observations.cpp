#include <ee_reference/ee_encoding_audit.hpp>

#include <initializer_list>

namespace ee = ee_reference;

int main()
{
    for (const auto& rule : ee::encoding_observations)
    {
        const ee::s_instruction* selected = nullptr;
        for (const auto& instruction : ee::all_instructions())
        {
            if (instruction.domain == ee::e_domain::r5900 && instruction.name == rule.name)
            {
                if (selected)
                {
                    return 1;
                }
                selected = &instruction;
            }
        }
        if (!selected || (selected->mask & rule.zero_mask) != 0 ||
            ee::find_encoding_observation(*selected) != &rule ||
            ee::observe_encoding_fields(*selected, selected->value) !=
                ee::e_encoding_observation_status::matches_observed_fields)
        {
            return 2;
        }
        for (unsigned bit = 0; bit < 32; ++bit)
        {
            const auto mask = std::uint32_t{1} << bit;
            const auto word = selected->value ^ mask;
            const auto expected = (mask & selected->mask) != 0
                ? ee::e_encoding_observation_status::selector_mismatch
                : (mask & rule.zero_mask) != 0
                    ? ee::e_encoding_observation_status::outside_observed_fields
                    : ee::e_encoding_observation_status::matches_observed_fields;
            if (ee::observe_encoding_fields(*selected, word) != expected)
            {
                return 3;
            }
        }
    }
    constexpr auto lui = ee::decode_ee(0x3c221234u);
    static_assert(lui.instruction->name == "lui");
    static_assert(ee::observe_encoding_fields(*lui.instruction, lui.raw) ==
        ee::e_encoding_observation_status::outside_observed_fields);
    static_assert(ee::observed_support(*lui.instruction, lui.raw) == ee::e_support_status::no_observed_rule);
    constexpr auto addiu = ee::decode_ee(0x24840001u);
    static_assert(ee::observe_encoding_fields(*addiu.instruction, addiu.raw) ==
        ee::e_encoding_observation_status::no_observation);
    // Exhaustive inventory accounting, not proof of every reserved bit.
    unsigned scalar_leaves = 0u, specialized_leaves = 0u, primary_leaves = 0u;
    for (const auto& ins : ee::all_instructions())
    {
        const auto audit = ee::audit_ee_encoding(ins);
        if (ins.domain != ee::e_domain::r5900)
        {
            if (audit)
            {
                return 4;
            }
            continue;
        }
        ++scalar_leaves;
        if (!audit || audit->primary_selector_conflict ||
            (audit->selector | audit->operands | audit->primary | audit->peer_zero |
             audit->support_zero | audit->specialized_fields | audit->unclassified) != 0xffffffffu ||
            (audit->unclassified & (audit->selector | audit->operands | audit->primary |
                audit->peer_zero | audit->support_zero | audit->specialized_fields)) != 0u ||
            audit->unclassified != 0u)
        {
            return 5;
        }
        specialized_leaves += audit->specialized_fields != 0u ? 1u : 0u;
        primary_leaves += audit->primary_observed ? 1u : 0u;
        const auto provenance = ee::ee_primary_evidence(ins);
        const auto word_audit = ee::audit_ee_word_encoding(ins.value);
        if (!provenance || !word_audit.primary || !word_audit.coverage ||
            word_audit.primary->pattern != provenance->pattern ||
            provenance->pattern->mask != audit->primary ||
            provenance->pattern->printed_page == 0u ||
            word_audit.fixed_fields != ee::e_spec_constraint::matches)
        {
            return 61;
        }
        // Independent per-bit operand membership oracle.
        for (unsigned bit = 0u; bit < 32u; ++bit)
        {
            bool used = false;
            for (const auto& operand : ee::instruction_operands(ins))
            {
                for (const auto field : {operand.first,operand.second,operand.component_bits})
                {
                    used |= field.width != 0u && bit >= field.lsb && bit - field.lsb < field.width;
                }
            }
            if (used != ((audit->operands & (1u << bit)) != 0u))
            {
                return 6;
            }
        }
    }
    if (scalar_leaves != 267u || specialized_leaves != 6u || primary_leaves != 267u)
    {
        return 7;
    }
    // Enumerate every raw register field combination and every immediate
    // independently of the generated selector/operand tables.
    for (const auto function : {0x20u,0x21u,0x24u,0x2cu,0x2du,0x17u,0x16u,0x2eu,0x2fu,
        0x27u,0x25u,4u,0x2au,0x2bu,7u,6u,0x22u,0x23u,0x26u,
        0x70000000u,0x70000020u,0x70000001u,0x70000021u,0x70000018u,0x70000019u})
    {
        const auto canonical = ee::decode_ee(function);
        if (!canonical.instruction)
        {
            return 13;
        }
        for (unsigned regs = 0u; regs < 32768u; ++regs)
        {
            const auto word = function | (regs << 11u);
            if (ee::decode_ee(word).instruction != canonical.instruction ||
                ee::specified_encoding_fields(*canonical.instruction,word) != ee::e_spec_constraint::matches ||
                ee::specified_encoding_fields(*canonical.instruction,word | 0x40u) != ee::e_spec_constraint::outside)
            {
                return 14;
            }
        }
    }
    // The constant shift forms use RT/RD/SA, not RS/RT/RD.
    for (const auto function : {0x38u,0x3cu,0x3bu,0x3au,0x3eu,0u,3u,2u})
    {
        const auto canonical = ee::decode_ee(function);
        if (!canonical.instruction)
        {
            return 17;
        }
        for (unsigned fields = 0u; fields < 32768u; ++fields)
        {
            const auto word = function | (fields << 6u);
            if (ee::decode_ee(word).instruction != canonical.instruction ||
                ee::specified_encoding_fields(*canonical.instruction,word) != ee::e_spec_constraint::matches ||
                ee::specified_encoding_fields(*canonical.instruction,word | 0x200000u) != ee::e_spec_constraint::outside)
            {
                return 18;
            }
        }
    }
    for (const auto opcode : {8u,9u,12u,24u,25u,13u,10u,11u,14u})
    {
        const auto canonical = ee::decode_ee(opcode << 26u);
        if (!canonical.instruction)
        {
            return 15;
        }
        for (unsigned imm = 0u; imm < 65536u; ++imm)
        {
            const auto word = (opcode << 26u) | 0x03ff0000u | imm;
            if (ee::decode_ee(word).instruction != canonical.instruction ||
                ee::specified_encoding_fields(*canonical.instruction,word) != ee::e_spec_constraint::matches)
            {
                return 16;
            }
        }
    }
    for (const auto function : {0x10u,0x12u,0x11u,0x13u,0x28u})
    {
        const auto canonical = ee::decode_ee(function);
        if (!canonical.instruction)
        {
            return 19;
        }
        const bool from_accumulator = (function & 1u) == 0u;
        for (unsigned reg = 0u; reg < 32u; ++reg)
        {
            const auto word = function | (reg << (from_accumulator ? 11u : 21u));
            const auto malformed = word | (from_accumulator ? 0x200000u : 0x800u);
            if (ee::decode_ee(word).instruction != canonical.instruction ||
                ee::specified_encoding_fields(*canonical.instruction,word) != ee::e_spec_constraint::matches ||
                ee::specified_encoding_fields(*canonical.instruction,malformed) != ee::e_spec_constraint::outside)
            {
                return 20;
            }
        }
    }
    // Primary branch diagrams: offset is a raw 16-bit field, while
    // REGIMM and zero-comparison forms fix the RT-position bits.
    struct s_branch_case
    {
        std::uint32_t value;
        std::string_view name;
        bool two_registers;
        bool link;
        bool fixed_zero_rt;
    };
    constexpr s_branch_case branches[] =
    {
        {0x10000000u,"beq",true,false,false},
        {0x50000000u,"beql",true,false,false},
        {0x04010000u,"bgez",false,false,false},
        {0x04110000u,"bgezal",false,true,false},
        {0x04130000u,"bgezall",false,true,false},
        {0x04030000u,"bgezl",false,false,false},
        {0x1c000000u,"bgtz",false,false,true},
        {0x5c000000u,"bgtzl",false,false,true},
        {0x18000000u,"blez",false,false,true},
        {0x58000000u,"blezl",false,false,true},
        {0x04000000u,"bltz",false,false,false},
        {0x04100000u,"bltzal",false,true,false},
        {0x04120000u,"bltzall",false,true,false},
        {0x04020000u,"bltzl",false,false,false},
        {0x14000000u,"bne",true,false,false},
        {0x54000000u,"bnel",true,false,false},
    };
    for (const auto& branch : branches)
    {
        const auto canonical = ee::decode_ee(branch.value);
        if (!canonical.instruction || canonical.instruction->name != branch.name)
        {
            return 21;
        }
        for (unsigned offset = 0u; offset < 65536u; ++offset)
        {
            const auto word = branch.value | 0x00200000u | offset;
            if (ee::decode_ee(word).instruction != canonical.instruction ||
                ee::specified_encoding_fields(*canonical.instruction,word) != ee::e_spec_constraint::matches)
            {
                return 22;
            }
        }
        for (unsigned rs = 0u; rs < 32u; ++rs)
        {
            const auto word = branch.value | (rs << 21u) | 0x8000u;
            const auto restriction = branch.link ? (rs == 31u ? ee::e_spec_constraint::outside :
                ee::e_spec_constraint::matches) : ee::e_spec_constraint::no_observation;
            if (ee::decode_ee(word).instruction != canonical.instruction ||
                ee::specified_encoding_fields(*canonical.instruction,word) != ee::e_spec_constraint::matches ||
                ee::specified_branch_link_source(word) != restriction)
            {
                return 23;
            }
            for (unsigned rt = 0u; rt < 32u; ++rt)
            {
                if (branch.two_registers &&
                    ee::specified_encoding_fields(*canonical.instruction,word | (rt << 16u)) != ee::e_spec_constraint::matches)
                {
                    return 24;
                }
                if (branch.fixed_zero_rt &&
                    ee::specified_encoding_fields(*canonical.instruction,word | (rt << 16u)) !=
                        (rt == 0u ? ee::e_spec_constraint::matches : ee::e_spec_constraint::outside))
                {
                    return 25;
                }
            }
        }
    }
    if (ee::specified_branch_link_source(0xffffffffu) != ee::e_spec_constraint::no_observation)
    {
        return 26;
    }
    // The software code field is variable, not reserved zero.
    for (const auto function : {0xcu,0xdu})
    {
        const auto canonical = ee::decode_ee(function);
        if (!canonical.instruction || canonical.instruction->name != (function == 0xcu ? "syscall" : "break"))
        {
            return 27;
        }
        for (unsigned code = 0u; code < 1048576u; ++code)
        {
            const auto word = function | (code << 6u);
            if (ee::decode_ee(word).instruction != canonical.instruction ||
                ee::specified_encoding_fields(*canonical.instruction,word) != ee::e_spec_constraint::matches)
            {
                return 28;
            }
        }
    }
    for (const auto function : {0x30u,0x31u,0x32u,0x33u,0x34u,0x36u})
    {
        const auto canonical = ee::decode_ee(function);
        if (!canonical.instruction)
        {
            return 29;
        }
        for (unsigned code = 0u; code < 1024u; ++code)
        {
            const auto word = function | (code << 6u) | 0x03ff0000u;
            if (ee::decode_ee(word).instruction != canonical.instruction ||
                ee::specified_encoding_fields(*canonical.instruction,word) != ee::e_spec_constraint::matches)
            {
                return 30;
            }
        }
    }
    for (const auto selector : {0x04080000u,0x04090000u,0x040a0000u,0x040b0000u,0x040c0000u,0x040e0000u})
    {
        const auto canonical = ee::decode_ee(selector);
        if (!canonical.instruction)
        {
            return 31;
        }
        for (unsigned imm = 0u; imm < 65536u; ++imm)
        {
            const auto word = selector | 0x03e00000u | imm;
            if (ee::decode_ee(word).instruction != canonical.instruction ||
                ee::specified_encoding_fields(*canonical.instruction,word) != ee::e_spec_constraint::matches)
            {
                return 32;
            }
        }
    }
    for (const auto opcode : {0x08000000u,0x0c000000u})
    {
        const auto canonical = ee::decode_ee(opcode);
        if (!canonical.instruction || canonical.instruction->name != (opcode == 0x08000000u ? "j" : "jal"))
        {
            return 33;
        }
        for (const auto index : {0u,0x01ffffffu,0x02000000u,0x03ffffffu})
        {
            const auto word = opcode | index;
            if (ee::decode_ee(word).instruction != canonical.instruction ||
                ee::specified_encoding_fields(*canonical.instruction,word) != ee::e_spec_constraint::matches)
            {
                return 34;
            }
        }
    }
    struct s_memory_case
    {
        unsigned opcode;
        std::string_view name;
        unsigned alignment;
    };
    constexpr s_memory_case memory_cases[] =
    {
        {32u,"lb",1u},
        {36u,"lbu",1u},
        {55u,"ld",8u},
        {26u,"ldl",1u},
        {27u,"ldr",1u},
        {33u,"lh",2u},
        {37u,"lhu",2u},
        {35u,"lw",4u},
        {34u,"lwl",1u},
        {38u,"lwr",1u},
        {39u,"lwu",4u},
        {40u,"sb",1u},
        {63u,"sd",8u},
        {44u,"sdl",1u},
        {45u,"sdr",1u},
        {41u,"sh",2u},
        {43u,"sw",4u},
        {42u,"swl",1u},
        {46u,"swr",1u},
        {30u,"lq",16u},
        {31u,"sq",16u},
        {51u,"pref",0u},
    };
    for (const auto& entry : memory_cases)
    {
        const auto opcode = entry.opcode << 26u;
        const auto canonical = ee::decode_ee(opcode);
        if (!canonical.instruction || canonical.instruction->name != entry.name)
        {
            return 35;
        }
        for (unsigned imm = 0u; imm < 65536u; ++imm)
        {
            const auto word = opcode | 0x03ff0000u | imm;
            if (ee::decode_ee(word).instruction != canonical.instruction ||
                ee::specified_encoding_fields(*canonical.instruction,word) != ee::e_spec_constraint::matches)
            {
                return 36;
            }
            const auto base = 0xfffffff8u;
            const auto offset = static_cast<std::int64_t>(imm) - (imm >= 32768u ? 65536 : 0);
            const auto effective = static_cast<std::uint32_t>(static_cast<std::int64_t>(base) + offset);
            const auto address = ee::specified_integer_memory_address(word,base);
            if (entry.alignment == 0u)
            {
                if (address)
                {
                    return 37;
                }
            }
            else if (!address || address->effective != effective ||
                address->translation_address != (entry.alignment == 16u ? effective / 16u * 16u : effective) ||
                address->alignment_fault != (entry.alignment != 16u && effective % entry.alignment != 0u))
            {
                return 38;
            }
        }
        // Every base and data register, including GPR0, at offset -1.
        for (unsigned rs = 0u; rs < 32u; ++rs)
        {
            for (unsigned rt = 0u; rt < 32u; ++rt)
            {
                const auto word = opcode | (rs << 21u) | (rt << 16u) | 0xffffu;
                if (ee::decode_ee(word).instruction != canonical.instruction ||
                    ee::specified_encoding_fields(*canonical.instruction,word) != ee::e_spec_constraint::matches)
                {
                    return 39;
                }
                const auto address = ee::specified_integer_memory_address(word,17u);
                if (entry.alignment != 0u && (!address || address->effective != (rs == 0u ? 0xffffffffu : 16u)))
                {
                    return 40;
                }
            }
        }
    }
    if (ee::specified_integer_memory_address(0u,0u) ||
        ee::specified_integer_memory_address(0x08000000u,0u))
    {
        return 41;
    }
    // Independently transcribed MMI patterns; unary forms fix RS to zero.
    struct s_mmi_case
    {
        std::uint32_t value;
        std::string_view name;
        bool unary;
    };
    constexpr s_mmi_case packed_arithmetic[] =
    {
        {0x70000168u,"pabsh",true},
        {0x70000068u,"pabsw",true},
        {0x70000208u,"paddb",false},
        {0x70000108u,"paddh",false},
        {0x70000608u,"paddsb",false},
        {0x70000508u,"paddsh",false},
        {0x70000408u,"paddsw",false},
        {0x70000628u,"paddub",false},
        {0x70000528u,"padduh",false},
        {0x70000428u,"padduw",false},
        {0x70000008u,"paddw",false},
        {0x70000128u,"padsbh",false},
        {0x70000489u,"pand",false},
        {0x700002a8u,"pceqb",false},
        {0x700001a8u,"pceqh",false},
        {0x700000a8u,"pceqw",false},
        {0x70000288u,"pcgtb",false},
        {0x70000188u,"pcgth",false},
        {0x70000088u,"pcgtw",false},
        {0x700006e9u,"pcpyh",true},
        {0x70000389u,"pcpyld",false},
        {0x700003a9u,"pcpyud",false},
        {0x700006a9u,"pexch",true},
        {0x700007a9u,"pexcw",true},
        {0x70000689u,"pexeh",true},
        {0x70000789u,"pexew",true},
        {0x70000788u,"pext5",true},
        {0x70000688u,"pextlb",false},
        {0x70000588u,"pextlh",false},
        {0x70000488u,"pextlw",false},
        {0x700006a8u,"pextub",false},
        {0x700005a8u,"pextuh",false},
        {0x700004a8u,"pextuw",false},
    };
    for (const auto& entry : packed_arithmetic)
    {
        const auto canonical = ee::decode_ee(entry.value);
        if (!canonical.instruction || canonical.instruction->name != entry.name)
        {
            return 42;
        }
        const unsigned combinations = entry.unary ? 1024u : 32768u;
        for (unsigned regs = 0u; regs < combinations; ++regs)
        {
            const auto word = entry.value | (regs << 11u);
            if (ee::decode_ee(word).instruction != canonical.instruction ||
                ee::specified_encoding_fields(*canonical.instruction,word) != ee::e_spec_constraint::matches)
            {
                return 43;
            }
            if (entry.unary && ee::specified_encoding_fields(*canonical.instruction,word | 0x200000u) !=
                ee::e_spec_constraint::outside)
            {
                return 44;
            }
        }
    }
    struct s_mmi_register_case
    {
        std::uint32_t value;
        std::string_view name;
        std::uint32_t variable_registers;
    };
    constexpr s_mmi_register_case packed_accumulator[] =
    {
        {0x70000749u,"pdivbw",0x03ff0000u},
        {0x70000369u,"pdivuw",0x03ff0000u},
        {0x70000349u,"pdivw",0x03ff0000u},
        {0x70000449u,"phmadh",0x03fff800u},
        {0x700002a9u,"pinteh",0x03fff800u},
        {0x70000289u,"pinth",0x03fff800u},
        {0x70000004u,"plzcw",0x03e0f800u},
        {0x70000409u,"pmaddh",0x03fff800u},
        {0x70000029u,"pmadduw",0x03fff800u},
        {0x70000009u,"pmaddw",0x03fff800u},
        {0x700001c8u,"pmaxh",0x03fff800u},
        {0x700000c8u,"pmaxw",0x03fff800u},
        {0x70000209u,"pmfhi",0x0000f800u},
        {0x70000249u,"pmflo",0x0000f800u},
        {0x700001e8u,"pminh",0x03fff800u},
        {0x700000e8u,"pminw",0x03fff800u},
        {0x70000509u,"pmsubh",0x03fff800u},
        {0x70000109u,"pmsubw",0x03fff800u},
        {0x70000229u,"pmthi",0x03e00000u},
        {0x70000269u,"pmtlo",0x03e00000u},
        {0x70000709u,"pmulth",0x03fff800u},
        {0x70000329u,"pmultuw",0x03fff800u},
        {0x70000309u,"pmultw",0x03fff800u},
        {0x700004e9u,"pnor",0x03fff800u},
        {0x700004a9u,"por",0x03fff800u},
        {0x700007c8u,"ppac5",0x001ff800u},
        {0x700006c8u,"ppacb",0x03fff800u},
        {0x700005c8u,"ppach",0x03fff800u},
        {0x700004c8u,"ppacw",0x03fff800u},
        {0x700006c9u,"prevh",0x001ff800u},
        {0x700007c9u,"prot3w",0x001ff800u},
        {0x70000089u,"psllvw",0x03fff800u},
        {0x700000e9u,"psravw",0x03fff800u},
        {0x700000c9u,"psrlvw",0x03fff800u},
        {0x70000248u,"psubb",0x03fff800u},
        {0x70000148u,"psubh",0x03fff800u},
        {0x70000648u,"psubsb",0x03fff800u},
        {0x70000548u,"psubsh",0x03fff800u},
        {0x70000448u,"psubsw",0x03fff800u},
        {0x70000668u,"psubub",0x03fff800u},
        {0x70000568u,"psubuh",0x03fff800u},
        {0x70000468u,"psubuw",0x03fff800u},
        {0x70000048u,"psubw",0x03fff800u},
        {0x700004c9u,"pxor",0x03fff800u},
        {0x700006e8u,"qfsrv",0x03fff800u},
    };
    for (const auto& entry : packed_accumulator)
    {
        const auto canonical = ee::decode_ee(entry.value);
        if (!canonical.instruction || canonical.instruction->name != entry.name)
        {
            return 45;
        }
        const unsigned rs_count = (entry.variable_registers & 0x03e00000u) != 0u ? 32u : 1u;
        const unsigned rt_count = (entry.variable_registers & 0x001f0000u) != 0u ? 32u : 1u;
        const unsigned rd_count = (entry.variable_registers & 0x0000f800u) != 0u ? 32u : 1u;
        for (unsigned rs = 0u; rs < rs_count; ++rs)
        {
            for (unsigned rt = 0u; rt < rt_count; ++rt)
            {
                for (unsigned rd = 0u; rd < rd_count; ++rd)
                {
                    const auto word = entry.value | (rs << 21u) | (rt << 16u) | (rd << 11u);
                    if (ee::decode_ee(word).instruction != canonical.instruction ||
                        ee::specified_encoding_fields(*canonical.instruction,word) != ee::e_spec_constraint::matches)
                    {
                        return 46;
                    }
                    for (const auto field : {0x00200000u,0x00010000u,0x00000800u})
                    {
                        if ((entry.variable_registers & field) == 0u &&
                            ee::specified_encoding_fields(*canonical.instruction,word | field) != ee::e_spec_constraint::outside)
                        {
                            return 47;
                        }
                    }
                }
            }
        }
    }
    constexpr s_mmi_register_case packed_shifts[] =
    {
        {0x70000034u,"psllh",0x001ff800u},
        {0x7000003cu,"psllw",0x001ff800u},
        {0x70000037u,"psrah",0x001ff800u},
        {0x7000003fu,"psraw",0x001ff800u},
        {0x70000036u,"psrlh",0x001ff800u},
        {0x7000003eu,"psrlw",0x001ff800u},
    };
    for (const auto& entry : packed_shifts)
    {
        const auto canonical = ee::decode_ee(entry.value);
        if (!canonical.instruction || canonical.instruction->name != entry.name)
        {
            return 48;
        }
        const bool restricted = entry.name == "psrah" || entry.name == "psrlh";
        for (unsigned fields = 0u; fields < 32768u; ++fields)
        {
            const auto word = entry.value | (fields << 6u);
            const auto range = restricted ? ((fields & 16u) != 0u ?
                ee::e_spec_constraint::outside : ee::e_spec_constraint::matches) :
                ee::e_spec_constraint::no_observation;
            if (ee::decode_ee(word).instruction != canonical.instruction ||
                ee::specified_encoding_fields(*canonical.instruction,word) != ee::e_spec_constraint::matches ||
                ee::specified_encoding_fields(*canonical.instruction,word | 0x200000u) != ee::e_spec_constraint::outside ||
                ee::specified_packed_shift_range(word) != range ||
                ee::specified_packed_shift_range(word | 0x200000u) != ee::e_spec_constraint::no_observation)
            {
                return 49;
            }
        }
    }
    for (const auto selector : {0x41000000u,0x41010000u,0x41020000u,0x41030000u,
        0x49000000u,0x49010000u,0x49020000u,0x49030000u})
    {
        const auto canonical = ee::decode_ee(selector);
        if (!canonical.instruction)
        {
            return 50;
        }
        for (unsigned offset = 0u; offset < 65536u; ++offset)
        {
            const auto word = selector | offset;
            if (ee::decode_ee(word).instruction != canonical.instruction ||
                ee::specified_encoding_fields(*canonical.instruction,word) != ee::e_spec_constraint::matches)
            {
                return 51;
            }
        }
    }
    for (const auto selector : {0x40000000u,0x40800000u})
    {
        const auto canonical = ee::decode_ee(selector);
        if (!canonical.instruction)
        {
            return 52;
        }
        for (unsigned rd = 0u; rd < 32u; ++rd)
        {
            for (unsigned low = 0u; low < 2048u; ++low)
            {
                const auto word = selector | (rd << 11u) | low;
                const bool allowed = rd == 24u ? (low == 0u || (low >= 2u && low <= 7u)) :
                    rd == 25u ? (low == 0u || low == 1u || low == 3u) : low == 0u;
                const auto transfer = ee::classify_cop0_transfer(word);
                if ((transfer.status == ee::e_cop0_transfer_status::recognized) != allowed ||
                    ee::specified_encoding_fields(*canonical.instruction,word) !=
                        ((low & 0x7c0u) == 0u ? ee::e_spec_constraint::matches : ee::e_spec_constraint::outside))
                {
                    return 53;
                }
            }
        }
    }
    for (const auto selector : {0x48200000u,0x48400000u,0x48a00000u,0x48c00000u})
    {
        const auto canonical = ee::decode_ee(selector);
        if (!canonical.instruction)
        {
            return 54;
        }
        for (unsigned registers = 0u; registers < 1024u; ++registers)
        {
            for (unsigned interlock = 0u; interlock < 2u; ++interlock)
            {
                const auto word = selector | (registers << 11u) | interlock;
                if (ee::decode_ee(word).instruction != canonical.instruction ||
                    ee::specified_encoding_fields(*canonical.instruction,word) != ee::e_spec_constraint::matches)
                {
                    return 55;
                }
                for (unsigned bit = 1u; bit <= 10u; ++bit)
                {
                    if (ee::specified_encoding_fields(*canonical.instruction,word | (1u << bit)) !=
                        ee::e_spec_constraint::outside)
                    {
                        return 56;
                    }
                }
            }
        }
    }
    for (const auto opcode : {49u,57u,54u,62u})
    {
        const auto canonical = ee::decode_ee(opcode << 26u);
        if (!canonical.instruction)
        {
            return 57;
        }
        const unsigned alignment = opcode == 49u || opcode == 57u ? 4u : 16u;
        for (unsigned offset = 0u; offset < 65536u; ++offset)
        {
            const auto word = (opcode << 26u) | 0x03ff0000u | offset;
            const auto signed_offset = static_cast<std::int64_t>(offset) - (offset >= 32768u ? 65536 : 0);
            const auto effective = static_cast<std::uint32_t>(0xfffffff8ll + signed_offset);
            const auto address = ee::specified_coprocessor_memory_address(word,0xfffffff8u);
            if (ee::specified_encoding_fields(*canonical.instruction,word) != ee::e_spec_constraint::matches ||
                !address || address->effective != effective || address->translation_address != effective ||
                address->alignment_fault != (effective % alignment != 0u) ||
                ee::specified_integer_memory_address(word,0xfffffff8u))
            {
                return 58;
            }
        }
        const auto zero_base = ee::specified_coprocessor_memory_address((opcode << 26u) | 0xffffu,0x10u);
        if (!zero_base || zero_base->effective != 0xffffffffu || !zero_base->alignment_fault)
        {
            return 59;
        }
    }
    if (ee::specified_coprocessor_memory_address(0x78000000u,0u) ||
        ee::specified_coprocessor_memory_address(0xbc000000u,0u))
    {
        return 60;
    }
    for (unsigned layout = 0u; layout < 32u; ++layout)
    {
        for (unsigned rd = 0u; rd < 32u; ++rd)
        {
            const auto word = 0x70000030u | (rd << 11u) | (layout << 6u);
            const auto decoded = ee::decode_ee(word);
            const auto format = ee::specified_pmfhl_format(word);
            if (!decoded.instruction || decoded.instruction->name != "pmfhl" ||
                ee::specified_encoding_fields(*decoded.instruction,word) != ee::e_spec_constraint::matches ||
                ee::specified_encoding_fields(*decoded.instruction,word | 0x10000u) != ee::e_spec_constraint::outside ||
                format.has_value() != (layout < 5u) ||
                (format && static_cast<unsigned>(*format) != layout) ||
                ee::specified_pmfhl_format(word | 0x10000u))
            {
                return 8;
            }
        }
        const auto sync_word = 0xfu | (layout << 6u);
        if (ee::specified_sync_class(sync_word,false) != (layout < 16u ?
            ee::e_ee_sync_class::memory : ee::e_ee_sync_class::pipeline) ||
            ee::specified_sync_class(sync_word,true) ||
            ee::specified_sync_class(sync_word | 0x800u,false))
        {
            return 9;
        }
    }
    for (unsigned rs = 0u; rs < 32u; ++rs)
    {
        for (unsigned rd = 0u; rd < 32u; ++rd)
        {
            const auto word = 9u | (rs << 21u) | (rd << 11u);
            const auto jump = ee::specified_register_jump(word,0xfffffffcu,0xdeadbeef12345679ull,false);
            if (jump.has_value() != (rs != rd) ||
                (jump && (jump->source != rs || jump->target != (rs == 0u ? 0u : 0x12345679u) ||
                    jump->target_fetch_alignment_fault != (rs != 0u) ||
                    jump->link.has_value() != (rd != 0u) ||
                    jump->link_value.has_value() != (rd != 0u) ||
                    (jump->link_value && *jump->link_value != 4u))))
            {
                return 10;
            }
        }
    }
    for (unsigned immediate = 0u; immediate < 65536u; ++immediate)
    {
        for (unsigned source = 0u; source < 16u; ++source)
        {
            if (ee::specified_sa_setup(0x04380000u | immediate,source) != ((source ^ immediate) % 16u)*8u ||
                ee::specified_sa_setup(0x04390000u | immediate,source) != ((source ^ immediate) % 8u)*16u)
            {
                return 11;
            }
        }
    }
    if (ee::specified_sa_setup(0x04180005u,0xffffffffu) != 40u ||
        ee::specified_register_jump(0x00200008u,0u,0x1003u,false)->target != 0x1003u ||
        ee::specified_register_jump(0x00200008u,0u,0x1003u,true) ||
        ee::specified_register_jump(0x00210008u,0u,0u,false))
    {
        return 12;
    }
    const auto inventory = ee::audit_ee_encoding_inventory();
    if (inventory.scalar_leaves != 267u || inventory.primary_patterns != 267u ||
        inventory.aggregate_patterns != 4u || inventory.individual_patterns != 263u ||
        inventory.ee_isa_patterns != 257u || inventory.ee_vu_patterns != 10u ||
        inventory.appendix_reconciled_patterns != 1u || inventory.missing_primary != 0u ||
        inventory.selector_conflicts != 0u || inventory.unclassified_leaves != 0u ||
        inventory.canonical_mismatches != 0u)
    {
        return 62;
    }
    unsigned scalar_rows = 0u;
    for (const auto& row : ee::specified_encodings)
    {
        if (row.domain != ee::e_domain::r5900)
        {
            continue;
        }
        ++scalar_rows;
        unsigned matches = 0u;
        for (const auto& ins : ee::all_instructions())
        {
            matches += ins.domain == row.domain && ins.name == row.name ? 1u : 0u;
        }
        if (matches != 1u)
        {
            return 63;
        }
    }
    if (scalar_rows != inventory.primary_patterns)
    {
        return 64;
    }
    for (unsigned index = 0u; index < 32u; ++index)
    {
        if (ee::audit_ee_word_encoding(0x44400000u | (index << 11u)).fcr_index !=
                (index == 0u || index == 31u ? ee::e_spec_constraint::matches : ee::e_spec_constraint::outside) ||
            ee::audit_ee_word_encoding(0x44c00000u | (index << 11u)).fcr_index !=
                (index == 31u ? ee::e_spec_constraint::matches : ee::e_spec_constraint::outside))
        {
            return 65;
        }
    }
    const auto unknown = ee::audit_ee_encoding_context(0x0000040fu,{});
    const auto delayed = ee::audit_ee_encoding_context(0x0000040fu,{true,{}});
    const auto ordinary = ee::audit_ee_encoding_context(0x0000040fu,{false,{}});
    const auto lq = ee::audit_ee_encoding_context(0x78220000u,{{},17u});
    const auto lqc2 = ee::audit_ee_encoding_context(0xd8220000u,{{},17u});
    if (unknown.delay_slot_placement != ee::e_spec_constraint::no_observation || unknown.sync_class ||
        delayed.delay_slot_placement != ee::e_spec_constraint::outside || delayed.sync_class ||
        ordinary.delay_slot_placement != ee::e_spec_constraint::matches ||
        ordinary.sync_class != ee::e_ee_sync_class::pipeline ||
        !lq.memory_address || lq.memory_address->translation_address != 16u || lq.memory_address->alignment_fault ||
        !lqc2.memory_address || lqc2.memory_address->translation_address != 17u || !lqc2.memory_address->alignment_fault ||
        ee::audit_ee_encoding_context(0x78220000u,{}).memory_address ||
        ee::audit_ee_encoding_context(0x4c000000u,{false,17u}).memory_address)
    {
        return 66;
    }
    return 0;
}
