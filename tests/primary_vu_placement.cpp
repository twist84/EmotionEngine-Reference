#include <ee_reference/primary_vu_placement.hpp>

namespace ee = ee_reference;

int main()
{
    for (unsigned address = 0u; address < 65536u; ++address)
    {
        const unsigned region = address >> 14u;
        const unsigned offset = address & 0x3fffu;
        const bool known = region >= 2u || offset < 4096u;
        for (const auto operating : {std::optional<bool>{},std::optional<bool>{false},std::optional<bool>{true}})
        {
            const auto loc = ee::primary_vu_memory_location(0x11000000u + address,operating);
            if (loc.has_value() != known)
            {
                return 1;
            }
            if (loc && (loc->offset != offset || loc->memory.unit != (region >= 2u ? ee::e_vu_unit::vu1 : ee::e_vu_unit::vu0) ||
                loc->memory.micro != (region % 2u == 0u) ||
                loc->memory.size_bytes != (region >= 2u ? 16384u : 4096u) ||
                loc->element_aligned != (offset % (region % 2u == 0u ? 8u : 16u) == 0u) ||
                loc->direct_access_documented != (operating ? std::optional<bool>{!*operating} : std::nullopt)))
            {
                return 2;
            }
        }
    }
    using l = ee::e_primary_vu_launch;
    using s = ee::e_primary_vu_state;
    using d = ee::e_primary_vu_event_disposition;
    for (unsigned u = 0u; u < 2u; ++u)
    {
        const auto unit = static_cast<ee::e_vu_unit>(u);
        const unsigned size = u == 0u ? 4096u : 16384u;
        for (unsigned source = 0u; source < 4u; ++source)
        {
            const bool supported = source == 3u || (u == 0u ? source < 2u : source == 2u);
            for (unsigned value = 0u; value < 65536u; ++value)
            {
                const bool valid = source < 2u ? value < size / 8u : value < size && value % 8u == 0u;
                const auto launch = ee::primary_vu_launch(unit,s::ready,static_cast<l>(source),value);
                if (launch.address_in_range != (supported ? std::optional<bool>{valid} : std::nullopt) ||
                    launch.byte_address != (supported && valid ? std::optional<std::uint32_t>{source < 2u ? value * 8u : value} : std::nullopt) ||
                    launch.disposition != (!supported ? d::not_documented : valid ? d::transition : d::indeterminate) ||
                    launch.next != (supported && valid ? std::optional<s>{s::run} : std::nullopt))
                {
                    return 3;
                }
            }
        }
        for (unsigned pc = 0u; pc < size; pc += 8u)
        {
            for (unsigned imm = 0u; imm < 2048u; ++imm)
            {
                const auto result = ee::primary_vu_delay_coordinates(unit,pc,imm);
                const int target = static_cast<int>(pc) + 8 +
                    (static_cast<int>(imm) - (imm >= 1024u ? 2048 : 0)) * 8;
                if (!result || result->delay_byte != pc + 8u || result->after_delay_byte != pc + 16u ||
                    result->delay_in_range != (pc + 8u < size) || result->after_delay_in_range != (pc + 16u < size) ||
                    result->relative_target_byte != target ||
                    result->target_in_range != (target >= 0 && target < static_cast<int>(size)))
                {
                    return 4;
                }
            }
        }
    }
    for (unsigned flags = 0u; flags < 128u; ++flags)
    {
        for (bool delay : {false,true})
        {
            const auto upper = (flags << 25u) | 0x2ffu;
            const auto placement = ee::primary_vu_placement(ee::e_vu_unit::vu0,0x40000000u,upper,delay);
            const bool literal = (flags & 64u) != 0u;
            if (placement.lower.has_value() == literal ||
                placement.nested_end_outside != (delay && (flags & 32u) != 0u) ||
                placement.lower_e_delay_outside != (!literal && delay) ||
                placement.control.reserved_zero != ((flags & 3u) == 0u))
            {
                return 5;
            }
        }
    }
    const auto conflict = ee::primary_vu_launch(ee::e_vu_unit::vu0,s::ready,l::vcallms,1u,true);
    if (!conflict.concurrent_ee_vif_conflict || conflict.next || conflict.disposition != d::indeterminate ||
        ee::primary_vu_launch(ee::e_vu_unit::vu0,s::run,l::vcallms,1u).disposition != d::ee_stall ||
        ee::primary_vu_launch(ee::e_vu_unit::vu1,s::run,l::cmsar1,8u).disposition != d::ignored ||
        ee::primary_vu_launch(ee::e_vu_unit::vu0,s::ready,l::vcallmsr,{}).next ||
        ee::primary_vu_memory_location(0x10ffffffu,false) ||
        ee::primary_vu_memory_location(0x11010000u,false) ||
        ee::primary_vu_delay_coordinates(ee::e_vu_unit::vu0,4096u) ||
        ee::primary_vu_delay_coordinates(ee::e_vu_unit::vu0,1u) ||
        ee::primary_vu_delay_coordinates(ee::e_vu_unit::vu0,0u,2048u))
    {
        return 6;
    }
    return 0;
}
