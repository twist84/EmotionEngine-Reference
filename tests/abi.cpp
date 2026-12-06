#include <ee_reference/abi.hpp>

namespace abi = ee_reference::abi;

static_assert(abi::ghidra_ee_model.pointer_bytes == 4);
static_assert(abi::ghidra_ee_model.long_bytes == 8);
static_assert(abi::generic_eabi32_model.long_bytes == 4);
static_assert(abi::generic_eabi64_model.pointer_bytes == 8);
static_assert(!abi::generic_eabi32_model.wchar_bytes);
static_assert(abi::ghidra_ee_integer_args.front() == 4 && abi::ghidra_ee_integer_args.back() == 11);
static_assert(abi::ghidra_ee_float_args.front() == 12 && abi::ghidra_ee_float_args.back() == 19);
static_assert(abi::ccc_dbx_register(31)->kind == abi::e_debug_register_class::gpr);
static_assert(!abi::ccc_dbx_register(32) && !abi::ccc_dbx_register(37));
static_assert(abi::ccc_dbx_register(38)->kind == abi::e_debug_register_class::fpr);
static_assert(abi::ccc_dbx_register(69)->index == 31 && !abi::ccc_dbx_register(70));

int main()
{
    return 0;
}
