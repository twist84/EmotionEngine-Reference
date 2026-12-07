#pragma once

#include <ee_reference/mwo3.hpp>

#include <algorithm>
#include <array>
#include <set>
#include <vector>

namespace ee_reference::analysis
{
struct s_overlay_input
{
    std::uint64_t key; // caller-provided identity, not a guest address or overlay number
    std::span<const std::uint8_t> bytes;
};

struct s_overlay_instance
{
    std::uint64_t key;
    elf::s_mwo3_header header;
    std::array<std::uint8_t,32> raw_name;
    elf::s_mwo3_placement placement;
};

struct s_overlay_relation
{
    std::size_t first, second;
    bool same_number, same_raw_name, same_load;
    // Bit 4*i+j corresponds to first interval i and second interval j:
    // 0 header, 1 text, 2 data, 3 BSS. Unknown is not disjoint.
    std::uint16_t comparable_mask, overlap_mask;
};

struct s_overlay_inventory
{
    std::vector<s_overlay_instance> instances;
    std::vector<s_overlay_relation> relations;
};

enum class e_overlay_inventory_error { invalid_image, duplicate_key, work_limit };

struct s_overlay_inventory_limits
{
    std::size_t instances = 128u, pairs = 8128u;
    std::uint64_t input_bytes = 256ULL * 1024ULL * 1024ULL;
};

// Only the selected MWo3 header-inclusive candidate placement profile.
// No active instance, shared code, relocation, simultaneous residency or
// owner inference, even for identical metadata or address intervals.
inline std::expected<s_overlay_inventory,e_overlay_inventory_error> observe_overlay_inventory(
    std::span<const s_overlay_input> inputs, s_overlay_inventory_limits limits = {})
{
    using e = e_overlay_inventory_error;
    if (inputs.size() > limits.instances)
    {
        return std::unexpected(e::work_limit);
    }
    s_overlay_inventory result;
    std::set<std::uint64_t> keys;
    for (const auto& input : inputs)
    {
        if (input.bytes.size() > limits.input_bytes)
        {
            return std::unexpected(e::work_limit);
        }
        limits.input_bytes -= input.bytes.size();
        if (!keys.insert(input.key).second)
        {
            return std::unexpected(e::duplicate_key);
        }
        const auto image = elf::read_mwo3(input.bytes);
        if (!image)
        {
            return std::unexpected(e::invalid_image);
        }
        s_overlay_instance instance{input.key,image->header,{},image->placement()};
        std::copy(image->raw_name.begin(),image->raw_name.end(),instance.raw_name.begin());
        result.instances.push_back(instance);
    }
    const auto ranges = [](const s_overlay_instance& instance)
    {
        const auto& p = instance.placement;
        return std::array{p.header,p.text,p.data,p.bss};
    };
    const auto known = [](const s_overlay_instance& instance,unsigned i,elf::s_mwo3_range range)
    {
        // A conflicting repeated BSS start is not a resolved coordinate.
        // Other intervals remain independently observable when they fit.
        return range.fits_address_space() && (i != 3u || instance.placement.bss_starts_agree);
    };
    for (std::size_t i = 0u; i < result.instances.size(); ++i)
    {
        const auto& a = result.instances[i];
        const auto ar = ranges(a);
        for (std::size_t j = i + 1u; j < result.instances.size(); ++j)
        {
            if (result.relations.size() >= limits.pairs)
            {
                return std::unexpected(e::work_limit);
            }
            const auto& b = result.instances[j];
            const auto br = ranges(b);
            s_overlay_relation relation{i,j,a.header.number == b.header.number,
                a.raw_name == b.raw_name,a.header.load == b.header.load,0u,0u};
            for (unsigned x = 0u; x < ar.size(); ++x)
            {
                for (unsigned y = 0u; y < br.size(); ++y)
                {
                    if (known(a,x,ar[x]) && known(b,y,br[y]))
                    {
                        const auto bit = static_cast<std::uint16_t>(1u << (4u*x+y));
                        relation.comparable_mask |= bit;
                        if (ar[x].begin < ar[x].end && br[y].begin < br[y].end &&
                            ar[x].begin < br[y].end && br[y].begin < ar[x].end)
                        {
                            relation.overlap_mask |= bit;
                        }
                    }
                }
            }
            result.relations.push_back(relation);
        }
    }
    return result;
}
}
