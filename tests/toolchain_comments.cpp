#include <ee_reference/toolchain_comments.hpp>

namespace elf = ee_reference::elf;

static_assert(elf::mw_mips_marker_version("MW MIPS C Compiler (2.4.1.01)") == "2.4.1.01");
static_assert(elf::mw_mips_marker_version("MW MIPS C Compiler (00.9.123.0)") == "00.9.123.0");
static_assert(!elf::mw_mips_marker_version("MW MIPS C Compiler ()"));
static_assert(!elf::mw_mips_marker_version("MW MIPS C Compiler (2.4.1)"));
static_assert(!elf::mw_mips_marker_version("MW MIPS C Compiler (2.4.1.01.2)"));
static_assert(!elf::mw_mips_marker_version("MW MIPS C Compiler (2..1.01)"));
static_assert(!elf::mw_mips_marker_version("MW MIPS C Compiler (2.4.1.01) "));
static_assert(!elf::mw_mips_marker_version("MW MIPS C Compiler (2.4.1.-1)"));
static_assert(!elf::mw_mips_marker_version("mw MIPS C Compiler (2.4.1.01)"));
static_assert(!elf::mw_mips_marker_version("XMW MIPS C Compiler (2.4.1.01)"));
static_assert(!elf::mw_mips_marker_version("MW MIPS C Compiler (2.4.1.)"));

int main()
{
    return 0;
}
