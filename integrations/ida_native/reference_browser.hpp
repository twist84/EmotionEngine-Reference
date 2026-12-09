#pragma once

#include "candidate_browser.hpp"
#include <ee_reference/abi.hpp>
#include <ee_reference/devices.hpp>
#include <ee_reference/primary_hardware_inventory.hpp>

namespace ee_ida
{
struct s_reference_row
{
    std::string category, name, location, evidence, details;
    const ee::s_register_layout* layout = nullptr;
};

inline std::string hex64(std::uint64_t value)
{
    return ee::hex_word(static_cast<std::uint32_t>(value >> 32)) +
        ee::hex_word(static_cast<std::uint32_t>(value)).substr(2);
}

inline std::string optional_mask(std::optional<std::uint64_t> value)
{
    return value ? hex64(*value) : "unknown";
}

inline std::string optional_number(std::optional<unsigned> value)
{
    return value ? std::to_string(*value) : "unknown";
}

inline std::string optional_flag(std::optional<bool> value)
{
    return value ? (*value ? "yes" : "no") : "unknown";
}

inline std::vector<s_reference_row> hardware_reference()
{
    namespace d = ee::devices;
    std::vector<s_reference_row> rows;
    for (const auto& reg : ee::all_mmio())
    {
        rows.push_back({"EE MMIO", std::string(reg.name), ee::hex_word(reg.address),
            "source-observed name", {}});
    }
    for (const auto& reg : ee::all_registers())
    {
        rows.push_back({reg.bank == ee::e_register_bank::cop0 ? "COP0" : "VU control",
            std::string(reg.name), std::to_string(reg.index), std::string(reg.classification),
            "width bits: " + (reg.width ? std::to_string(reg.width) : "unknown")});
    }
    for (const auto& policy : d::all_mmio_policies())
    {
        std::string details = "width bytes=" + std::to_string(policy.width_bytes) +
            "; policy=" + std::string(policy.policy) + "; mask=" + optional_mask(policy.mask);
        for (const auto& field : d::mmio_policy_fields(policy))
        {
            details += "; " + ee::hex_word(field.mask) + ": " + std::string(field.policy);
        }
        details += "; " + std::string(policy.notes);
        rows.push_back({"MMIO policy", std::string(policy.name), ee::hex_word(policy.address),
            "source-observed policy", std::move(details)});
    }
    for (const auto& reg : d::primary_hardware_registers())
    {
        using space = d::e_primary_hardware_space;
        using access = d::e_specified_register_access;
        std::string category = reg.space == space::ee_mmio ? "EE MMIO" :
            reg.space == space::gs_ad ? "GS A+D index" : "GS privileged index";
        std::string details = "documented=" + optional_mask(reg.documented_mask) +
            "; read=" + optional_mask(reg.read_mask) + "; write=" + optional_mask(reg.write_mask);
        details += "; width=" + optional_number(reg.width_bits);
        details += "; access=";
        details += !reg.access ? "unknown" : *reg.access == access::read_write ? "RW" :
            *reg.access == access::read_only ? "RO" : "WO";
        details += "; stopped=" + optional_flag(reg.requires_stopped);
        details += "; pause=" + optional_flag(reg.requires_pause);
        details += reg.width_conflict ? "; width conflict=yes" : "; width conflict=no";
        details += "; required one=" + optional_mask(reg.required_one_mask) +
            "; required zero=" + optional_mask(reg.required_zero_mask);
        std::string name = std::string(reg.domain) + "." + std::string(reg.name);
        if (reg.instance)
        {
            name += " [" + std::to_string(*reg.instance) + "]";
        }
        rows.push_back({std::move(category), std::move(name), ee::hex_word(reg.location),
            "primary " + std::string(reg.manual) + " 6.0 pp." +
                std::to_string(reg.first_page) + "-" + std::to_string(reg.last_page),
            std::move(details)});
    }
    for (const auto& layout : ee::all_register_layouts())
    {
        rows.push_back({"Field layout", std::string(layout.name),
            std::to_string(layout.width) + " bits", std::string(layout.source),
            std::string(layout.notes), &layout});
    }
    return rows;
}

template<typename t_read>
std::optional<ee::s_u128> read_layout_value(const ee::s_register_layout& layout,
    std::uint64_t start, t_read read)
{
    if (layout.width == 0 || layout.width > 128 || layout.width % 8 != 0 ||
        start > UINT64_MAX - layout.width / 8u)
    {
        return {};
    }
    ee::s_u128 result{};
    for (unsigned i = 0; i < layout.width / 8u; ++i)
    {
        const auto byte = read(start + i);
        if (!byte)
        {
            return {};
        }
        auto& part = i < 8u ? result.low : result.high;
        part |= std::uint64_t{*byte} << ((i % 8u) * 8u);
    }
    return result;
}

inline std::vector<s_reference_row> field_reference(const ee::s_register_layout& layout,
    std::optional<ee::s_u128> value)
{
    std::vector<s_reference_row> rows;
    for (const auto& field : ee::register_fields(layout))
    {
        const auto extracted = value ? ee::extract_register_field(*value, field) : std::nullopt;
        rows.push_back({"Field", std::string(field.name), std::to_string(field.lsb) +
            " + " + std::to_string(field.width) + " bits", std::string(layout.source),
            extracted ? hex64(*extracted) : "not supplied / unavailable"});
    }
    return rows;
}

inline std::vector<s_reference_row> abi_reference()
{
    namespace abi = ee::abi;
    std::vector<s_reference_row> rows;
    const auto model = [&](std::string name, const abi::s_data_model& m)
    {
        const std::array<std::pair<const char*, std::optional<unsigned>>, 9> types{{
            {"pointer",m.pointer_bytes}, {"short",m.short_bytes}, {"int",m.int_bytes},
            {"long",m.long_bytes}, {"long long",m.long_long_bytes}, {"float",m.float_bytes},
            {"double",m.double_bytes}, {"long double",m.long_double_bytes}, {"wchar",m.wchar_bytes}}};
        for (const auto& [type, size] : types)
        {
            rows.push_back({name, type, optional_number(size) + " bytes",
                "scoped ABI model", "not an inferred function ABI"});
        }
    };
    model("Ghidra EE", abi::ghidra_ee_model);
    model("Generic EABI32", abi::generic_eabi32_model);
    model("Generic EABI64", abi::generic_eabi64_model);
    const auto registers = [&](std::string name, const auto& values, const char* prefix)
    {
        std::string details;
        for (auto reg : values)
        {
            if (!details.empty())
            {
                details += ", ";
            }
            details += prefix + std::to_string(reg);
        }
        rows.push_back({"Ghidra EE", std::move(name), {}, "source-observed compiler model", std::move(details)});
    };
    registers("Integer arguments", abi::ghidra_ee_integer_args, "r");
    registers("Float arguments", abi::ghidra_ee_float_args, "f");
    registers("Unaffected GPRs", abi::ghidra_ee_unaffected_gprs, "r");
    registers("Unaffected FPRs", abi::ghidra_ee_unaffected_fprs, "f");
    rows.push_back({"Ghidra EE", "Stack parameter alignment",
        std::to_string(abi::ghidra_ee_stack_parameter_alignment) + " bytes", "source-observed compiler model", {}});
    rows.push_back({"Ghidra EE", "Argument slot limits",
        std::to_string(abi::ghidra_ee_integer_arg_max_bytes) + " / " +
        std::to_string(abi::ghidra_ee_float_arg_max_bytes) + " bytes",
        "source-observed compiler model", "integer / floating point"});
    for (unsigned i = 0; i <= 69; ++i)
    {
        const auto reg = abi::ccc_dbx_register(i);
        rows.push_back({"CCC DBX", std::to_string(i), reg ?
            (reg->kind == abi::e_debug_register_class::gpr ? "r" : "f") + std::to_string(reg->index)
            : "unsupported", "source-observed debug numbering", "not instruction encoding"});
    }
    return rows;
}
}
