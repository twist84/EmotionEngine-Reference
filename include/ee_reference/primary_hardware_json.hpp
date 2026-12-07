#pragma once

#include <ee_reference/primary_hardware_inventory.hpp>
#include <ee_reference/device_json.hpp>

namespace ee_reference::devices
{
inline void write_primary_hardware_inventory_json(std::ostream& out)
{
    namespace j = json_detail;
    const auto rows = primary_hardware_registers();
    out << std::dec << std::noshowpos << "{\"kind\":\"primary_hardware_inventory\",\"interchange_version\":"
        << interchange_version << ",\"evidence\":\"primary_specification\",\"count\":" << rows.size()
        << ",\"registers\":[";
    bool first = true;
    const auto mask = [&out](std::optional<std::uint64_t> value)
    {
        if (value)
        {
            j::hex64(out,*value);
        }
        else
        {
            out << "null";
        }
    };
    const auto number = [&out](std::optional<unsigned> value)
    {
        if (value)
        {
            out << *value;
        }
        else
        {
            out << "null";
        }
    };
    const auto flag = [&out](std::optional<bool> value)
    {
        if (value)
        {
            j::boolean(out,*value);
        }
        else
        {
            out << "null";
        }
    };
    for (const auto& reg : rows)
    {
        if (!first)
        {
            out << ',';
        }
        first = false;
        out << "{\"domain\":";
        j::name(out,reg.domain);
        out << ",\"name\":";
        j::name(out,reg.name);
        out << ",\"space\":";
        j::name(out,reg.space == e_primary_hardware_space::ee_mmio ? "ee_mmio" :
            reg.space == e_primary_hardware_space::gs_ad ? "gs_ad" : "gs_privileged_index");
        out << ",\"location\":" << reg.location << ",\"instance\":";
        number(reg.instance);
        out << ",\"manual\":";
        j::name(out,reg.manual);
        out << ",\"edition\":\"6.0\",\"first_page\":" << reg.first_page << ",\"last_page\":" << reg.last_page
            << ",\"documented_mask\":";
        mask(reg.documented_mask);
        out << ",\"read_mask\":";
        mask(reg.read_mask);
        out << ",\"write_mask\":";
        mask(reg.write_mask);
        out << ",\"access\":";
        if (reg.access)
        {
            j::name(out,*reg.access == e_specified_register_access::read_write ? "read_write" :
                *reg.access == e_specified_register_access::read_only ? "read_only" : "write_only");
        }
        else
        {
            out << "null";
        }
        out << ",\"width_bits\":";
        number(reg.width_bits);
        out << ",\"requires_stopped\":";
        flag(reg.requires_stopped);
        out << ",\"requires_pause\":";
        flag(reg.requires_pause);
        out << ",\"width_conflict\":";
        j::boolean(out,reg.width_conflict);
        out << ",\"required_one_mask\":";
        mask(reg.required_one_mask);
        out << ",\"required_zero_mask\":";
        mask(reg.required_zero_mask);
        out << '}';
    }
    out << "]}\n";
}
}
