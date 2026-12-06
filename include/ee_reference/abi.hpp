#pragma once

#include <array>
#include <optional>

namespace ee_reference::abi
{
// Source-inspected decompiler model, not a complete hardware ABI.
struct s_data_model
{
    unsigned pointer_bytes, short_bytes, int_bytes, long_bytes;
    unsigned long_long_bytes, float_bytes, double_bytes;
    std::optional<unsigned> long_double_bytes, wchar_bytes;
};

inline constexpr s_data_model ghidra_ee_model{4, 2, 4, 8, 8, 4, 8, 16, 2};
inline constexpr s_data_model generic_eabi32_model{4, 2, 4, 4, 8, 4, 8, {}, {}};
inline constexpr s_data_model generic_eabi64_model{8, 2, 4, 8, 8, 4, 8, {}, {}};

inline constexpr std::array<unsigned, 8> ghidra_ee_integer_args{4, 5, 6, 7, 8, 9, 10, 11};
inline constexpr std::array<unsigned, 8> ghidra_ee_float_args{12, 13, 14, 15, 16, 17, 18, 19};
inline constexpr std::array<unsigned, 11> ghidra_ee_unaffected_gprs{16, 17, 18, 19, 20, 21, 22, 23, 28, 29, 30};
inline constexpr std::array<unsigned, 6> ghidra_ee_unaffected_fprs{20, 22, 24, 26, 28, 30};
inline constexpr unsigned ghidra_ee_stack_parameter_alignment = 8;
inline constexpr unsigned ghidra_ee_integer_arg_max_bytes = 8;
inline constexpr unsigned ghidra_ee_float_arg_max_bytes = 4;

enum class e_debug_register_class { gpr, fpr };

struct s_debug_register
{
    e_debug_register_class kind;
    unsigned index;
};

// CCC's observed supported DBX subset, not a complete DBX table.
constexpr std::optional<s_debug_register> ccc_dbx_register(unsigned number)
{
    if (number < 32)
    {
        return s_debug_register{e_debug_register_class::gpr, number};
    }
    if (number >= 38 && number <= 69)
    {
        return s_debug_register{e_debug_register_class::fpr, number - 38};
    }
    return std::nullopt;
}
}
