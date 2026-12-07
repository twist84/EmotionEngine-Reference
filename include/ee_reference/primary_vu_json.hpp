#pragma once

#include <ee_reference/primary_vu_inventory.hpp>
#include <ee_reference/disassembly.hpp>

namespace ee_reference
{
inline std::string primary_vu_inventory_json()
{
    constexpr auto inventory = primary_vu_inventory();
    constexpr std::string_view states[] = {"ready","run","stop"};
    constexpr std::string_view events[] = {"reset_completed","force_break_observed",
        "d_stop_observed","t_stop_observed","micro_e_completed","macro_completed",
        "ee_call","vif_call","cmsar1_write","macro_issue"};
    constexpr std::string_view dispositions[] = {"transition","unchanged","ee_stall",
        "vif_unavailable","ignored","indeterminate","not_documented"};
    constexpr std::string_view publication_names[] = {"fmac","integer_calculation",
        "integer_load","div","sqrt","rsqrt"};
    constexpr std::string_view flag_names[] = {"none","fmac","product_sum","clip",
        "div","sqrt","rsqrt","fcset","fsset"};
    constexpr std::string_view collision_names[] = {"independent","lower_clip_replaces",
        "unresolved_status","unspecified"};
    constexpr std::string_view writers[] = {"lower","upper","cop2"};
    const auto boolean = [](bool value) { return value ? "true" : "false"; };
    const auto number = [](std::optional<std::uint32_t> value)
    {
        return value ? std::to_string(*value) : std::string{"null"};
    };
    const auto unit_name = [](e_vu_unit unit)
    {
        return quote_json(unit == e_vu_unit::vu0 ? "vu0" : "vu1");
    };
    auto result = interchange_prefix("primary_vu_inventory") +
        ",\"evidence\":\"primary_specification\",\"manual\":\"EE-VU\",\"edition\":\"6.0\",\"ccrs\":[";
    for (unsigned i = 0u; i < inventory.ccrs.size(); ++i)
    {
        if (i != 0u)
        {
            result += ',';
        }
        const auto& row = inventory.ccrs[i];
        result += "{\"index\":" + std::to_string(i) + ",\"metadata\":";
        if (row)
        {
            result += "{\"name\":" + quote_json(row->name) +
                ",\"printed_page\":" + std::to_string(row->printed_page) +
                ",\"read_mask\":" + number(row->read_mask) +
                ",\"write_mask\":" + std::to_string(row->write_mask) +
                ",\"initial_value\":" + number(row->initial_value) +
                ",\"constant_zero\":" + boolean(row->constant_zero) + "}";
        }
        else
        {
            result += "null";
        }
        result += '}';
    }
    result += "],\"memories\":[";
    bool first = true;
    const auto separator = [&result,&first]()
    {
        if (!first)
        {
            result += ',';
        }
        first = false;
    };
    for (const auto& row : inventory.memories)
    {
        separator();
        result += "{\"unit\":" + unit_name(row.unit) + ",\"micro\":" + boolean(row.micro) +
            ",\"ee_byte_base\":" + std::to_string(row.base) +
            ",\"size_bytes\":" + std::to_string(row.size_bytes) +
            ",\"element_bytes\":" + std::to_string(row.element_bytes) + "}";
    }
    result += "],\"lifecycle\":[";
    first = true;
    for (const auto& row : inventory.lifecycle)
    {
        separator();
        result += "{\"unit\":" + unit_name(row.unit) +
            ",\"prior\":" + quote_json(states[static_cast<unsigned>(row.prior)]) +
            ",\"event\":" + quote_json(events[static_cast<unsigned>(row.event)]) +
            ",\"disposition\":" + quote_json(dispositions[static_cast<unsigned>(row.result.disposition)]) +
            ",\"next\":" + (row.result.next ?
                quote_json(states[static_cast<unsigned>(*row.result.next)]) : "null") + "}";
    }
    result += "],\"publications\":[";
    first = true;
    for (unsigned i = 0u; i < inventory.publications.size(); ++i)
    {
        separator();
        const auto& row = inventory.publications[i];
        result += "{\"operation\":" + quote_json(publication_names[i]) +
            ",\"t_to_writeback\":" + std::to_string(row.t_to_writeback) +
            ",\"t_to_ordinary_operand\":" + std::to_string(row.t_to_ordinary_operand) + "}";
    }
    result += "],\"flags\":[";
    first = true;
    for (unsigned i = 0u; i < inventory.flags.size(); ++i)
    {
        separator();
        const auto& row = inventory.flags[i];
        result += "{\"effect\":" + quote_json(flag_names[i]) + ",\"mac\":" + std::to_string(row.mac) +
            ",\"status_result\":" + std::to_string(row.status_result) +
            ",\"status_sticky\":" + std::to_string(row.status_sticky) +
            ",\"status_clear\":" + std::to_string(row.status_clear) +
            ",\"clip\":" + std::to_string(row.clip) +
            ",\"sticky_replace\":" + boolean(row.sticky_replace) +
            ",\"clip_replace\":" + boolean(row.clip_replace) +
            ",\"product_sticky\":" + boolean(row.product_sticky) + "}";
    }
    result += "],\"flag_collisions\":[";
    first = true;
    for (unsigned i = 0u; i < inventory.collisions.size(); ++i)
    {
        for (unsigned j = 0u; j < inventory.collisions[i].size(); ++j)
        {
            separator();
            result += "{\"upper\":" + quote_json(flag_names[i]) +
                ",\"lower\":" + quote_json(flag_names[j]) +
                ",\"disposition\":" + quote_json(collision_names[
                    static_cast<unsigned>(inventory.collisions[i][j])]) + "}";
        }
    }
    result += "],\"write_priorities\":[";
    first = true;
    for (unsigned i = 0u; i < inventory.write_priorities.size(); ++i)
    {
        separator();
        const auto winner = inventory.write_priorities[i];
        result += "{\"lower\":" + std::string{boolean((i & 1u) != 0u)} +
            ",\"upper\":" + boolean((i & 2u) != 0u) +
            ",\"cop2\":" + boolean((i & 4u) != 0u) +
            ",\"winner\":" + (winner ? quote_json(writers[static_cast<unsigned>(*winner)]) : "null") + "}";
    }
    return result + "]}";
}
}
