#include <ee_reference/metadata.hpp>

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
    return 0;
}
