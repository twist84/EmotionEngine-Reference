#include <ee_reference/metadata.hpp>
#include <ee_reference/integer_candidate.hpp>
#include <ee_reference/ee_sa.hpp>

namespace ee = ee_reference;

static_assert(ee::all_hilo().size() == 19);
static_assert(ee::all_writebacks().size() == 128);
static_assert(ee::all_mmi_lanes().size() == 61);
static_assert(ee::all_mmio().size() == 194);
static_assert(ee::all_register_layouts().size() == 81);
static_assert(ee::find_mmio(0x10000000u)->name == "T0_COUNT");
static_assert(ee::find_mmio(0x10003ca0u)->name == "VIF1_BASE");
static_assert(ee::find_register(ee::e_register_bank::cop0, 12)->name == "status");
static_assert(ee::find_register(ee::e_register_bank::vu_control, 0)->width == 16);
static_assert(ee::find_writeback(*ee::decode_ee(0x20000000u).instruction)->write_bits == 64);
static_assert(ee::extract_register_field({0xf000000000000000ULL, 0x12ULL}, {"cross", 60, 12}) == 0x12f);
static_assert(ee::extract_register_field({0, ~std::uint64_t{0}}, {"high", 64, 64}) == ~std::uint64_t{0});
static_assert(!ee::extract_register_field({0, 0}, {"invalid", 127, 2}));

int main()
{
    std::size_t count = 0;
    for (const auto& layout : ee::all_register_layouts())
    {
        const auto fields = ee::register_fields(layout);
        if (ee::find_register_layout(layout.source, layout.name) != &layout ||
            fields.size() != layout.field_count)
        {
            return 1;
        }
        count += fields.size();
        for (const auto& field : fields)
        {
            if (field.lsb + field.width > layout.width ||
                !ee::extract_register_field({0, 0}, field).has_value())
            {
                return 2;
            }
        }
    }
    if (count != 404)
    {
        return 3;
    }
    for (const auto& record : ee::all_mmi_lanes())
    {
        const auto sources = ee::lane_sources(record);
        if (sources.size() != record.source_count || record.lane_bits * record.lanes != 128 ||
            (!sources.empty() && sources.size() != record.lanes))
        {
            return 4;
        }
        for (const auto& source : sources)
        {
            if (source.lane >= record.lanes || (source.source != "rs" && source.source != "rt"))
            {
                return 5;
            }
        }
    }
    unsigned recorded_vectors = 0;
    for (const auto& record : ee::all_hilo())
    {
        recorded_vectors += record.recorded_vectors;
        if (record.bank_pairs.count % 2 != 0 || record.bank_pairs.count > 4 ||
            record.bank_order.count > 4 || ee::accumulator_layouts(record).size() != record.layout_count)
        {
            return 6;
        }
        if (record.name == "pmfhl" && ee::accumulator_layouts(record).size() != 5)
        {
            return 7;
        }
    }
    if (recorded_vectors != 320)
    {
        return 8;
    }
    // Cross-check selected source-inspected writeback descriptions against
    // the typed destination fields, without treating them as execution rules.
    std::size_t writebacks = 0, hilo = 0, lanes = 0;
    for (const auto& instruction : ee::all_instructions())
    {
        if (const auto* wb = ee::find_writeback(instruction))
        {
            ++writebacks;
            unsigned destinations = 0;
            for (const auto& operand : ee::instruction_operands(instruction))
            {
                if (operand.kind == ee::e_operand_kind::gpr && operand.name == wb->destination)
                {
                    ++destinations;
                    if (operand.first.width != 5u || operand.second.width != 0u ||
                        (operand.access != ee::e_access::write && operand.access != ee::e_access::read_write &&
                         operand.access != ee::e_access::conditional_write) ||
                        (operand.access == ee::e_access::conditional_write) != wb->conditional)
                    {
                        return 9;
                    }
                }
            }
            if (destinations != 1u || (wb->write_bits != 64u && wb->write_bits != 128u) ||
                wb->preserve_upper_bits != 128u - wb->write_bits ||
                wb->source_result_bits == 0u || wb->source_result_bits > wb->write_bits)
            {
                return 10;
            }
        }
        if (const auto* bank = ee::find_hilo(instruction))
        {
            ++hilo;
            unsigned destinations = 0;
            for (const auto& operand : ee::instruction_operands(instruction))
            {
                if (operand.kind == ee::e_operand_kind::gpr && operand.access == ee::e_access::write)
                {
                    ++destinations;
                }
            }
            if ((bank->rd_bits != 0u && bank->rd_bits != 128u) ||
                destinations != (bank->rd_bits == 0u ? 0u : 1u))
            {
                return 11;
            }
        }
        lanes += ee::find_mmi_lanes(instruction) != nullptr ? 1u : 0u;
    }
    if (writebacks != ee::all_writebacks().size() || hilo != ee::all_hilo().size() ||
        lanes != ee::all_mmi_lanes().size())
    {
        return 12;
    }

    // Compare the existing numerical candidate with the independent
    // writeback metadata for its entire supported operation inventory.
    // This checks state isolation and preservation, not new arithmetic.
    constexpr std::array<std::uint32_t,32> selectors{
        0x21u,0x23u,0x2du,0x2fu,0x24u,0x25u,0x26u,0x27u,0x2au,0x2bu,
        0x70000008u,0x70000048u,0x70000108u,0x70000148u,0x70000208u,0x70000248u,
        0x70000408u,0x70000448u,0x70000508u,0x70000548u,0x70000608u,0x70000648u,
        0x70000428u,0x70000468u,0x70000528u,0x70000568u,0x70000628u,0x70000668u,
        0x70000489u,0x700004a9u,0x700004c9u,0x700004e9u};
    static_assert(selectors.size() == std::size(ee::integer_candidate_detail::operations));
    constexpr std::array<std::array<unsigned,3>,6> layouts{{
        {1,2,3},{1,2,1},{1,2,2},{1,1,1},{0,2,3},{1,0,0}}};
    constexpr std::array<ee::s_integer_gpr,4> patterns{{
        {0x7fffffffULL,0x807f0100ffff0001ULL}, {1u,0x01017f80ffff0001ULL},
        {0x80000000ULL,0xfedcba9876543210ULL}, {0xffffffffffffffffULL,0x0123456789abcdefULL}}};
    for (const auto selector : selectors)
    {
        const auto decoded = ee::decode_ee(selector);
        if (!decoded.instruction || decoded.status != ee::e_selector_status::recognized)
        {
            return 13;
        }
        const auto* wb = ee::find_writeback(*decoded.instruction);
        if (!wb || wb->conditional || wb->destination != "rd")
        {
            return 14;
        }
        for (const auto& layout : layouts)
        {
            const auto rs = layout[0], rt = layout[1], rd = layout[2];
            for (std::size_t sample = 0; sample < patterns.size(); ++sample)
            {
                ee::s_integer_local_state state{};
                for (unsigned reg = 0; reg < 32u; ++reg)
                {
                    state.gpr[reg] = {0xdead000000000000ULL + reg,0xbeef000000000000ULL + reg};
                }
                state.gpr[1] = patterns[sample];
                state.gpr[2] = patterns[(sample + 1u) % patterns.size()];
                const auto before = state;
                ee::s_integer_local_state separate{};
                separate.gpr[1] = before.read(rs);
                separate.gpr[2] = before.read(rt);
                separate.gpr[3] = before.gpr[rd];
                const auto word = selector | (rs << 21u) | (rt << 16u) | (rd << 11u);
                if (ee::retire_integer_candidate(state, word) != ee::e_integer_local_status::completed ||
                    ee::retire_integer_candidate(separate, selector | 0x00221800u) != ee::e_integer_local_status::completed)
                {
                    return 15;
                }
                auto expected = before;
                if (rd != 0u)
                {
                    expected.gpr[rd] = separate.gpr[3];
                    const auto value = state.gpr[rd];
                    if (wb->preserve_upper_bits == 64u && value[1] != before.gpr[rd][1])
                    {
                        return 16;
                    }
                    if (wb->extension == "sign" && wb->source_result_bits == 32u &&
                        (value[0] >> 32u) != ((value[0] & 0x80000000u) != 0u ? 0xffffffffu : 0u))
                    {
                        return 17;
                    }
                    if (wb->extension == "zero" && wb->source_result_bits == 1u && value[0] > 1u)
                    {
                        return 18;
                    }
                }
                if (state.gpr != expected.gpr)
                {
                    return 19;
                }
                // Vary only the separate old destination. A full-width
                // result cannot depend on that register's prior contents.
                auto changed = separate;
                changed.gpr[3] = {~before.gpr[rd][0],~before.gpr[rd][1]};
                if (ee::retire_integer_candidate(changed, selector | 0x00221800u) != ee::e_integer_local_status::completed ||
                    changed.gpr[3][0] != separate.gpr[3][0] ||
                    (wb->write_bits == 128u && changed.gpr[3][1] != separate.gpr[3][1]) ||
                    (wb->preserve_upper_bits == 64u && changed.gpr[3][1] != ~before.gpr[rd][1]))
                {
                    return 20;
                }
            }
        }
    }
    // All encoded immediates, both setup forms, nonzero/zero GPR sources.
    // Semantic counts are distinct from MFSA's opaque saved representation.
    for (unsigned immediate = 0u; immediate < 65536u; ++immediate)
    {
        for (unsigned low = 0u; low < 16u; ++low)
        {
            const auto source = 0xabcdef9876543210ULL | low;
            if (ee::specified_sa_setup_bits(0x04380000u | immediate, source) != ((low ^ immediate) & 15u) * 8u ||
                ee::specified_sa_setup_bits(0x04390000u | immediate, source) != ((low ^ immediate) & 7u) * 16u ||
                ee::specified_sa_setup_bits(0x04180000u | immediate, source) != (immediate & 15u) * 8u ||
                ee::specified_sa_setup_bits(0x04190000u | immediate, source) != (immediate & 7u) * 16u)
            {
                return 21;
            }
        }
    }
    if (ee::specified_sa_setup_bits(0x00200029u, 8u) ||
        ee::specified_sa_setup_bits(0x00001828u, 0u) ||
        ee::specified_sa_setup_bits(0x702218e8u, 0u))
    {
        return 22;
    }
    // Independently extract the expected byte window from a numerical
    // 256-bit concatenation; exercise all setup-derived shifts and rotation.
    for (const auto& rs : patterns)
    {
        for (const auto& rt : patterns)
        {
            std::array<unsigned,32> bytes{};
            for (unsigned i = 0u; i < 16u; ++i)
            {
                bytes[i] = static_cast<unsigned>((rt[i / 8u] >> ((i % 8u) * 8u)) & 255u);
                bytes[16u + i] = static_cast<unsigned>((rs[i / 8u] >> ((i % 8u) * 8u)) & 255u);
            }
            for (unsigned shift = 0u; shift < 16u; ++shift)
            {
                ee::s_integer_gpr expected{};
                for (unsigned i = 0u; i < 16u; ++i)
                {
                    expected[i / 8u] |= std::uint64_t{bytes[i + shift]} << ((i % 8u) * 8u);
                }
                if (ee::specified_qfsrv_value(rs, rt, shift * 8u) != expected)
                {
                    return 23;
                }
            }
        }
    }
    for (unsigned shift = 0u; shift <= 256u; ++shift)
    {
        if (ee::specified_qfsrv_value({}, {}, shift).has_value() != (shift <= 120u && shift % 8u == 0u))
        {
            return 24;
        }
    }
    return 0;
}
