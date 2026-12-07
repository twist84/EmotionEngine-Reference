#pragma once

#include <ee_reference/reference.hpp>

namespace ee_reference
{
// Specified operand subset, not a complete legality classifier.
enum class e_spec_constraint { no_observation, matches, outside };

struct s_spec_encoding
{
    e_domain domain;
    std::string_view name;
    std::uint32_t mask, value;
    unsigned printed_page;
};

// Selected independently checked complete fixed-field patterns.
// R5900 rows: EE-ISA, except scalar COP2 branch/register/memory
// forms (EE-VU pp.230-239). VU rows: EE-VU. All version 6.0.
// Aggregate CACHE, PMFHL and COP0 transfer rows give common fixed bits
// only, not legality of the operation/format/register subfields.
// This does not establish exception behavior for unmatched fields.
inline constexpr s_spec_encoding specified_encodings[] =
{
    {e_domain::r5900, "div", 0xfc00ffffu, 0x0000001au, 51},
    {e_domain::r5900, "divu", 0xfc00ffffu, 0x0000001bu, 53},
    {e_domain::r5900, "lui", 0xffe00000u, 0x3c000000u, 78},
    {e_domain::r5900, "phmsbh", 0xfc0007ffu, 0x70000549u, 211},
    {e_domain::r5900, "bc0tl", 0xffff0000u, 0x41030000u, 293},
    {e_domain::r5900, "di", 0xffffffffu, 0x42000039u, 314},
    {e_domain::r5900, "ei", 0xffffffffu, 0x42000038u, 315},
    {e_domain::r5900, "eret", 0xffffffffu, 0x42000018u, 316},
    {e_domain::r5900, "tlbr", 0xffffffffu, 0x42000001u, 338},
    {e_domain::r5900, "abs_s", 0xffff003fu, 0x46000005u, 342},
    {e_domain::r5900, "c_eq", 0xffe007ffu, 0x46000032u, 349},
    {e_domain::r5900, "c_f", 0xffe007ffu, 0x46000030u, 350},
    {e_domain::r5900, "c_le", 0xffe007ffu, 0x46000036u, 351},
    {e_domain::r5900, "c_lt", 0xffe007ffu, 0x46000034u, 352},
    {e_domain::r5900, "cvt_s", 0xffff003fu, 0x46800020u, 355},
    {e_domain::r5900, "mfc1", 0xffe007ffu, 0x44000000u, 364},
    {e_domain::r5900, "mtc1", 0xffe007ffu, 0x44800000u, 371},
    {e_domain::r5900, "mov_s", 0xffff003fu, 0x46000006u, 366},
    {e_domain::r5900, "neg_s", 0xffff003fu, 0x46000007u, 374},
    {e_domain::r5900, "adda_s", 0xffe007ffu, 0x46000018u, 344},
    {e_domain::r5900, "mula_s", 0xffe007ffu, 0x4600001au, 373},
    {e_domain::r5900, "cfc1", 0xffe007ffu, 0x44400000u, 353},
    {e_domain::r5900, "ctc1", 0xffe007ffu, 0x44c00000u, 354},
    {e_domain::r5900, "cvt_w", 0xffff003fu, 0x46000024u, 356},
    {e_domain::r5900, "div_s", 0xffe0003fu, 0x46000003u, 357},
    {e_domain::r5900, "sqrt_s", 0xffe0f83fu, 0x46000004u, 376},
    {e_domain::r5900, "add_s", 0xffe0003fu, 0x46000000u, 343},
    {e_domain::r5900, "sub_s", 0xffe0003fu, 0x46000001u, 377},
    {e_domain::r5900, "mul_s", 0xffe0003fu, 0x46000002u, 372},
    {e_domain::r5900, "rsqrt_s", 0xffe0003fu, 0x46000016u, 375},
    {e_domain::r5900, "suba_s", 0xffe007ffu, 0x46000019u, 378},
    {e_domain::r5900, "madd_s", 0xffe0003fu, 0x4600001cu, 359},
    {e_domain::r5900, "msub_s", 0xffe0003fu, 0x4600001du, 367},
    {e_domain::r5900, "madda_s", 0xffe007ffu, 0x4600001eu, 361},
    {e_domain::r5900, "msuba_s", 0xffe007ffu, 0x4600001fu, 369},
    {e_domain::r5900, "max_s", 0xffe0003fu, 0x46000028u, 363},
    {e_domain::r5900, "min_s", 0xffe0003fu, 0x46000029u, 365},
    {e_domain::r5900, "bc1f", 0xffff0000u, 0x45000000u, 345},
    {e_domain::r5900, "bc1t", 0xffff0000u, 0x45010000u, 347},
    {e_domain::r5900, "bc1fl", 0xffff0000u, 0x45020000u, 346},
    {e_domain::r5900, "bc1tl", 0xffff0000u, 0x45030000u, 348},
    {e_domain::r5900, "jalr", 0xfc1f07ffu, 0x00000009u, 67},
    {e_domain::r5900, "jr", 0xfc1fffffu, 0x00000008u, 68},
    {e_domain::r5900, "sync", 0xfffff83fu, 0x0000000fu, 121},
    {e_domain::r5900, "mtlo1", 0xfc1fffffu, 0x70000013u, 150},
    {e_domain::r5900, "mtsa", 0xfc1fffffu, 0x00000029u, 151},
    {e_domain::r5900, "mtsab", 0xfc1f0000u, 0x04180000u, 152},
    {e_domain::r5900, "mtsah", 0xfc1f0000u, 0x04190000u, 153},
    {e_domain::r5900, "pmthl", 0xfc1fffffu, 0x70000031u, 244},
    {e_domain::r5900, "mfhi1", 0xffff07ffu, 0x70000010u, 146},
    {e_domain::r5900, "mflo1", 0xffff07ffu, 0x70000012u, 147},
    {e_domain::r5900, "mthi1", 0xfc1fffffu, 0x70000011u, 149},
    {e_domain::r5900, "div1", 0xfc00ffffu, 0x7000001au, 138},
    {e_domain::r5900, "divu1", 0xfc00ffffu, 0x7000001bu, 140},
    {e_domain::r5900, "movz", 0xfc0007ffu, 0x0000000au, 88},
    {e_domain::r5900, "movn", 0xfc0007ffu, 0x0000000bu, 87},
    {e_domain::r5900, "dsllv", 0xfc0007ffu, 0x00000014u, 56},
    {e_domain::r5900, "mult", 0xfc0007ffu, 0x00000018u, 154},
    {e_domain::r5900, "multu", 0xfc0007ffu, 0x00000019u, 156},
    {e_domain::r5900, "dsra32", 0xffe0003fu, 0x0000003fu, 58},
    // ADDI p.25 diagram conflicts with the appendix selector on p.396.
    {e_domain::r5900, "add", 0xfc0007ffu, 0x00000020u, 24},
    {e_domain::r5900, "addi", 0xfc000000u, 0x20000000u, 396},
    {e_domain::r5900, "addiu", 0xfc000000u, 0x24000000u, 26},
    {e_domain::r5900, "addu", 0xfc0007ffu, 0x00000021u, 27},
    {e_domain::r5900, "and", 0xfc0007ffu, 0x00000024u, 28},
    {e_domain::r5900, "andi", 0xfc000000u, 0x30000000u, 29},
    {e_domain::r5900, "dadd", 0xfc0007ffu, 0x0000002cu, 47},
    {e_domain::r5900, "daddi", 0xfc000000u, 0x60000000u, 48},
    {e_domain::r5900, "daddiu", 0xfc000000u, 0x64000000u, 49},
    {e_domain::r5900, "daddu", 0xfc0007ffu, 0x0000002du, 50},
    {e_domain::r5900, "dsll", 0xffe0003fu, 0x00000038u, 54},
    {e_domain::r5900, "dsll32", 0xffe0003fu, 0x0000003cu, 55},
    {e_domain::r5900, "dsra", 0xffe0003fu, 0x0000003bu, 57},
    {e_domain::r5900, "dsrav", 0xfc0007ffu, 0x00000017u, 59},
    {e_domain::r5900, "dsrl", 0xffe0003fu, 0x0000003au, 60},
    {e_domain::r5900, "dsrl32", 0xffe0003fu, 0x0000003eu, 61},
    {e_domain::r5900, "dsrlv", 0xfc0007ffu, 0x00000016u, 62},
    {e_domain::r5900, "dsub", 0xfc0007ffu, 0x0000002eu, 63},
    {e_domain::r5900, "dsubu", 0xfc0007ffu, 0x0000002fu, 64},
    {e_domain::r5900, "mfhi", 0xffff07ffu, 0x00000010u, 85},
    {e_domain::r5900, "mflo", 0xffff07ffu, 0x00000012u, 86},
    {e_domain::r5900, "mthi", 0xfc1fffffu, 0x00000011u, 89},
    {e_domain::r5900, "mtlo", 0xfc1fffffu, 0x00000013u, 90},
    {e_domain::r5900, "nor", 0xfc0007ffu, 0x00000027u, 93},
    {e_domain::r5900, "or", 0xfc0007ffu, 0x00000025u, 94},
    {e_domain::r5900, "ori", 0xfc000000u, 0x34000000u, 95},
    {e_domain::r5900, "sll", 0xffe0003fu, 0x00000000u, 104},
    {e_domain::r5900, "sllv", 0xfc0007ffu, 0x00000004u, 105},
    {e_domain::r5900, "slt", 0xfc0007ffu, 0x0000002au, 106},
    {e_domain::r5900, "slti", 0xfc000000u, 0x28000000u, 107},
    {e_domain::r5900, "sltiu", 0xfc000000u, 0x2c000000u, 108},
    {e_domain::r5900, "sltu", 0xfc0007ffu, 0x0000002bu, 109},
    {e_domain::r5900, "sra", 0xffe0003fu, 0x00000003u, 110},
    {e_domain::r5900, "srav", 0xfc0007ffu, 0x00000007u, 111},
    {e_domain::r5900, "srl", 0xffe0003fu, 0x00000002u, 112},
    {e_domain::r5900, "srlv", 0xfc0007ffu, 0x00000006u, 113},
    {e_domain::r5900, "sub", 0xfc0007ffu, 0x00000022u, 114},
    {e_domain::r5900, "subu", 0xfc0007ffu, 0x00000023u, 115},
    {e_domain::r5900, "xor", 0xfc0007ffu, 0x00000026u, 135},
    {e_domain::r5900, "xori", 0xfc000000u, 0x38000000u, 136},
    {e_domain::r5900, "madd", 0xfc0007ffu, 0x70000000u, 142},
    {e_domain::r5900, "madd1", 0xfc0007ffu, 0x70000020u, 143},
    {e_domain::r5900, "maddu", 0xfc0007ffu, 0x70000001u, 144},
    {e_domain::r5900, "maddu1", 0xfc0007ffu, 0x70000021u, 145},
    {e_domain::r5900, "mfsa", 0xffff07ffu, 0x00000028u, 148},
    {e_domain::r5900, "mult1", 0xfc0007ffu, 0x70000018u, 155},
    {e_domain::r5900, "multu1", 0xfc0007ffu, 0x70000019u, 157},
    {e_domain::r5900, "beq", 0xfc000000u, 0x10000000u, 30},
    {e_domain::r5900, "beql", 0xfc000000u, 0x50000000u, 31},
    {e_domain::r5900, "bgez", 0xfc1f0000u, 0x04010000u, 32},
    {e_domain::r5900, "bgezal", 0xfc1f0000u, 0x04110000u, 33},
    {e_domain::r5900, "bgezall", 0xfc1f0000u, 0x04130000u, 34},
    {e_domain::r5900, "bgezl", 0xfc1f0000u, 0x04030000u, 35},
    {e_domain::r5900, "bgtz", 0xfc1f0000u, 0x1c000000u, 36},
    {e_domain::r5900, "bgtzl", 0xfc1f0000u, 0x5c000000u, 37},
    {e_domain::r5900, "blez", 0xfc1f0000u, 0x18000000u, 38},
    {e_domain::r5900, "blezl", 0xfc1f0000u, 0x58000000u, 39},
    {e_domain::r5900, "bltz", 0xfc1f0000u, 0x04000000u, 40},
    {e_domain::r5900, "bltzal", 0xfc1f0000u, 0x04100000u, 41},
    {e_domain::r5900, "bltzall", 0xfc1f0000u, 0x04120000u, 42},
    {e_domain::r5900, "bltzl", 0xfc1f0000u, 0x04020000u, 43},
    {e_domain::r5900, "bne", 0xfc000000u, 0x14000000u, 44},
    {e_domain::r5900, "bnel", 0xfc000000u, 0x54000000u, 45},
    {e_domain::r5900, "j", 0xfc000000u, 0x08000000u, 65},
    {e_domain::r5900, "jal", 0xfc000000u, 0x0c000000u, 66},
    {e_domain::r5900, "break", 0xfc00003fu, 0x0000000du, 46},
    {e_domain::r5900, "syscall", 0xfc00003fu, 0x0000000cu, 122},
    {e_domain::r5900, "teq", 0xfc00003fu, 0x00000034u, 123},
    {e_domain::r5900, "teqi", 0xfc1f0000u, 0x040c0000u, 124},
    {e_domain::r5900, "tge", 0xfc00003fu, 0x00000030u, 125},
    {e_domain::r5900, "tgei", 0xfc1f0000u, 0x04080000u, 126},
    {e_domain::r5900, "tgeiu", 0xfc1f0000u, 0x04090000u, 127},
    {e_domain::r5900, "tgeu", 0xfc00003fu, 0x00000031u, 128},
    {e_domain::r5900, "tlt", 0xfc00003fu, 0x00000032u, 129},
    {e_domain::r5900, "tlti", 0xfc1f0000u, 0x040a0000u, 130},
    {e_domain::r5900, "tltiu", 0xfc1f0000u, 0x040b0000u, 131},
    {e_domain::r5900, "tltu", 0xfc00003fu, 0x00000033u, 132},
    {e_domain::r5900, "tne", 0xfc00003fu, 0x00000036u, 133},
    {e_domain::r5900, "tnei", 0xfc1f0000u, 0x040e0000u, 134},
    {e_domain::r5900, "lb", 0xfc000000u, 0x80000000u, 69},
    {e_domain::r5900, "lbu", 0xfc000000u, 0x90000000u, 70},
    {e_domain::r5900, "ld", 0xfc000000u, 0xdc000000u, 71},
    {e_domain::r5900, "ldl", 0xfc000000u, 0x68000000u, 72},
    {e_domain::r5900, "ldr", 0xfc000000u, 0x6c000000u, 74},
    {e_domain::r5900, "lh", 0xfc000000u, 0x84000000u, 76},
    {e_domain::r5900, "lhu", 0xfc000000u, 0x94000000u, 77},
    {e_domain::r5900, "lw", 0xfc000000u, 0x8c000000u, 79},
    {e_domain::r5900, "lwl", 0xfc000000u, 0x88000000u, 80},
    {e_domain::r5900, "lwr", 0xfc000000u, 0x98000000u, 82},
    {e_domain::r5900, "lwu", 0xfc000000u, 0x9c000000u, 84},
    {e_domain::r5900, "sb", 0xfc000000u, 0xa0000000u, 97},
    {e_domain::r5900, "sd", 0xfc000000u, 0xfc000000u, 98},
    {e_domain::r5900, "sdl", 0xfc000000u, 0xb0000000u, 99},
    {e_domain::r5900, "sdr", 0xfc000000u, 0xb4000000u, 101},
    {e_domain::r5900, "sh", 0xfc000000u, 0xa4000000u, 103},
    {e_domain::r5900, "sw", 0xfc000000u, 0xac000000u, 116},
    {e_domain::r5900, "swl", 0xfc000000u, 0xa8000000u, 117},
    {e_domain::r5900, "swr", 0xfc000000u, 0xb8000000u, 119},
    {e_domain::r5900, "lq", 0xfc000000u, 0x78000000u, 141},
    {e_domain::r5900, "sq", 0xfc000000u, 0x7c000000u, 287},
    {e_domain::r5900, "pref", 0xfc000000u, 0xcc000000u, 96},
    {e_domain::r5900, "pabsh", 0xffe007ffu, 0x70000168u, 158},
    {e_domain::r5900, "pabsw", 0xffe007ffu, 0x70000068u, 159},
    {e_domain::r5900, "paddb", 0xfc0007ffu, 0x70000208u, 160},
    {e_domain::r5900, "paddh", 0xfc0007ffu, 0x70000108u, 161},
    {e_domain::r5900, "paddsb", 0xfc0007ffu, 0x70000608u, 162},
    {e_domain::r5900, "paddsh", 0xfc0007ffu, 0x70000508u, 164},
    {e_domain::r5900, "paddsw", 0xfc0007ffu, 0x70000408u, 166},
    {e_domain::r5900, "paddub", 0xfc0007ffu, 0x70000628u, 168},
    {e_domain::r5900, "padduh", 0xfc0007ffu, 0x70000528u, 170},
    {e_domain::r5900, "padduw", 0xfc0007ffu, 0x70000428u, 172},
    {e_domain::r5900, "paddw", 0xfc0007ffu, 0x70000008u, 174},
    {e_domain::r5900, "padsbh", 0xfc0007ffu, 0x70000128u, 175},
    {e_domain::r5900, "pand", 0xfc0007ffu, 0x70000489u, 176},
    {e_domain::r5900, "pceqb", 0xfc0007ffu, 0x700002a8u, 177},
    {e_domain::r5900, "pceqh", 0xfc0007ffu, 0x700001a8u, 179},
    {e_domain::r5900, "pceqw", 0xfc0007ffu, 0x700000a8u, 181},
    {e_domain::r5900, "pcgtb", 0xfc0007ffu, 0x70000288u, 183},
    {e_domain::r5900, "pcgth", 0xfc0007ffu, 0x70000188u, 185},
    {e_domain::r5900, "pcgtw", 0xfc0007ffu, 0x70000088u, 187},
    {e_domain::r5900, "pcpyh", 0xffe007ffu, 0x700006e9u, 189},
    {e_domain::r5900, "pcpyld", 0xfc0007ffu, 0x70000389u, 190},
    {e_domain::r5900, "pcpyud", 0xfc0007ffu, 0x700003a9u, 191},
    {e_domain::r5900, "pexch", 0xffe007ffu, 0x700006a9u, 198},
    {e_domain::r5900, "pexcw", 0xffe007ffu, 0x700007a9u, 199},
    {e_domain::r5900, "pexeh", 0xffe007ffu, 0x70000689u, 200},
    {e_domain::r5900, "pexew", 0xffe007ffu, 0x70000789u, 201},
    {e_domain::r5900, "pext5", 0xffe007ffu, 0x70000788u, 202},
    {e_domain::r5900, "pextlb", 0xfc0007ffu, 0x70000688u, 203},
    {e_domain::r5900, "pextlh", 0xfc0007ffu, 0x70000588u, 204},
    {e_domain::r5900, "pextlw", 0xfc0007ffu, 0x70000488u, 205},
    {e_domain::r5900, "pextub", 0xfc0007ffu, 0x700006a8u, 206},
    {e_domain::r5900, "pextuh", 0xfc0007ffu, 0x700005a8u, 207},
    {e_domain::r5900, "pextuw", 0xfc0007ffu, 0x700004a8u, 208},
    {e_domain::r5900, "pdivbw", 0xfc00ffffu, 0x70000749u, 192},
    {e_domain::r5900, "pdivuw", 0xfc00ffffu, 0x70000369u, 194},
    {e_domain::r5900, "pdivw", 0xfc00ffffu, 0x70000349u, 196},
    {e_domain::r5900, "phmadh", 0xfc0007ffu, 0x70000449u, 209},
    {e_domain::r5900, "pinteh", 0xfc0007ffu, 0x700002a9u, 213},
    {e_domain::r5900, "pinth", 0xfc0007ffu, 0x70000289u, 214},
    {e_domain::r5900, "plzcw", 0xfc1f07ffu, 0x70000004u, 215},
    {e_domain::r5900, "pmaddh", 0xfc0007ffu, 0x70000409u, 216},
    {e_domain::r5900, "pmadduw", 0xfc0007ffu, 0x70000029u, 218},
    {e_domain::r5900, "pmaddw", 0xfc0007ffu, 0x70000009u, 220},
    {e_domain::r5900, "pmaxh", 0xfc0007ffu, 0x700001c8u, 222},
    {e_domain::r5900, "pmaxw", 0xfc0007ffu, 0x700000c8u, 224},
    {e_domain::r5900, "pmfhi", 0xffff07ffu, 0x70000209u, 226},
    {e_domain::r5900, "pmflo", 0xffff07ffu, 0x70000249u, 234},
    {e_domain::r5900, "pminh", 0xfc0007ffu, 0x700001e8u, 235},
    {e_domain::r5900, "pminw", 0xfc0007ffu, 0x700000e8u, 237},
    {e_domain::r5900, "pmsubh", 0xfc0007ffu, 0x70000509u, 239},
    {e_domain::r5900, "pmsubw", 0xfc0007ffu, 0x70000109u, 241},
    {e_domain::r5900, "pmthi", 0xfc1fffffu, 0x70000229u, 243},
    {e_domain::r5900, "pmtlo", 0xfc1fffffu, 0x70000269u, 245},
    {e_domain::r5900, "pmulth", 0xfc0007ffu, 0x70000709u, 246},
    {e_domain::r5900, "pmultuw", 0xfc0007ffu, 0x70000329u, 248},
    {e_domain::r5900, "pmultw", 0xfc0007ffu, 0x70000309u, 250},
    {e_domain::r5900, "pnor", 0xfc0007ffu, 0x700004e9u, 252},
    {e_domain::r5900, "por", 0xfc0007ffu, 0x700004a9u, 253},
    {e_domain::r5900, "ppac5", 0xffe007ffu, 0x700007c8u, 254},
    {e_domain::r5900, "ppacb", 0xfc0007ffu, 0x700006c8u, 256},
    {e_domain::r5900, "ppach", 0xfc0007ffu, 0x700005c8u, 257},
    {e_domain::r5900, "ppacw", 0xfc0007ffu, 0x700004c8u, 258},
    {e_domain::r5900, "prevh", 0xffe007ffu, 0x700006c9u, 259},
    {e_domain::r5900, "prot3w", 0xffe007ffu, 0x700007c9u, 260},
    {e_domain::r5900, "psllh", 0xffe0003fu, 0x70000034u, 261},
    {e_domain::r5900, "psllw", 0xffe0003fu, 0x7000003cu, 263},
    {e_domain::r5900, "psrah", 0xffe0003fu, 0x70000037u, 264},
    {e_domain::r5900, "psraw", 0xffe0003fu, 0x7000003fu, 266},
    {e_domain::r5900, "psrlh", 0xffe0003fu, 0x70000036u, 267},
    {e_domain::r5900, "psrlw", 0xffe0003fu, 0x7000003eu, 269},
    {e_domain::r5900, "psllvw", 0xfc0007ffu, 0x70000089u, 262},
    {e_domain::r5900, "psravw", 0xfc0007ffu, 0x700000e9u, 265},
    {e_domain::r5900, "psrlvw", 0xfc0007ffu, 0x700000c9u, 268},
    {e_domain::r5900, "psubb", 0xfc0007ffu, 0x70000248u, 270},
    {e_domain::r5900, "psubh", 0xfc0007ffu, 0x70000148u, 271},
    {e_domain::r5900, "psubsb", 0xfc0007ffu, 0x70000648u, 272},
    {e_domain::r5900, "psubsh", 0xfc0007ffu, 0x70000548u, 274},
    {e_domain::r5900, "psubsw", 0xfc0007ffu, 0x70000448u, 276},
    {e_domain::r5900, "psubub", 0xfc0007ffu, 0x70000668u, 278},
    {e_domain::r5900, "psubuh", 0xfc0007ffu, 0x70000568u, 280},
    {e_domain::r5900, "psubuw", 0xfc0007ffu, 0x70000468u, 282},
    {e_domain::r5900, "psubw", 0xfc0007ffu, 0x70000048u, 284},
    {e_domain::r5900, "pxor", 0xfc0007ffu, 0x700004c9u, 285},
    {e_domain::r5900, "qfsrv", 0xfc0007ffu, 0x700006e8u, 286},
    {e_domain::r5900, "pmfhl", 0xffff003fu, 0x70000030u, 228},
    {e_domain::r5900, "cache", 0xfc000000u, 0xbc000000u, 294},
    {e_domain::r5900, "lwc1", 0xfc000000u, 0xc4000000u, 358},
    {e_domain::r5900, "swc1", 0xfc000000u, 0xe4000000u, 379},
    {e_domain::r5900, "mfc0", 0xffe007c0u, 0x40000000u, 318},
    {e_domain::r5900, "mtc0", 0xffe007c0u, 0x40800000u, 328},
    {e_domain::r5900, "bc0f", 0xffff0000u, 0x41000000u, 290},
    {e_domain::r5900, "bc0fl", 0xffff0000u, 0x41020000u, 291},
    {e_domain::r5900, "bc0t", 0xffff0000u, 0x41010000u, 292},
    {e_domain::r5900, "tlbp", 0xffffffffu, 0x42000008u, 337},
    {e_domain::r5900, "tlbwi", 0xffffffffu, 0x42000002u, 339},
    {e_domain::r5900, "tlbwr", 0xffffffffu, 0x42000006u, 340},
    {e_domain::r5900, "bc2f", 0xffff0000u, 0x49000000u, 230},
    {e_domain::r5900, "bc2fl", 0xffff0000u, 0x49020000u, 231},
    {e_domain::r5900, "bc2t", 0xffff0000u, 0x49010000u, 232},
    {e_domain::r5900, "bc2tl", 0xffff0000u, 0x49030000u, 233},
    {e_domain::r5900, "cfc2", 0xffe007feu, 0x48400000u, 234},
    {e_domain::r5900, "ctc2", 0xffe007feu, 0x48c00000u, 235},
    {e_domain::r5900, "lqc2", 0xfc000000u, 0xd8000000u, 236},
    {e_domain::r5900, "qmfc2", 0xffe007feu, 0x48200000u, 237},
    {e_domain::r5900, "qmtc2", 0xffe007feu, 0x48a00000u, 238},
    {e_domain::r5900, "sqc2", 0xfc000000u, 0xf8000000u, 239},
    {e_domain::vu_upper, "abs", 0x060007ffu, 0x000001fdu, 66},
    {e_domain::vu_upper, "add", 0x0600003fu, 0x00000028u, 67},
    {e_domain::vu_upper, "addi", 0x061f003fu, 0x00000022u, 68},
    {e_domain::vu_upper, "addq", 0x061f003fu, 0x00000020u, 69},
    {e_domain::vu_upper, "addx", 0x0600003fu, 0x00000000u, 70},
    {e_domain::vu_upper, "addy", 0x0600003fu, 0x00000001u, 70},
    {e_domain::vu_upper, "addz", 0x0600003fu, 0x00000002u, 70},
    {e_domain::vu_upper, "addw", 0x0600003fu, 0x00000003u, 70},
    {e_domain::vu_upper, "adda", 0x060007ffu, 0x000002bcu, 71},
    {e_domain::vu_upper, "addai", 0x061f07ffu, 0x0000023eu, 72},
    {e_domain::vu_upper, "addaq", 0x061f07ffu, 0x0000023cu, 73},
    {e_domain::vu_upper, "addax", 0x060007ffu, 0x0000003cu, 74},
    {e_domain::vu_upper, "adday", 0x060007ffu, 0x0000003du, 74},
    {e_domain::vu_upper, "addaz", 0x060007ffu, 0x0000003eu, 74},
    {e_domain::vu_upper, "addaw", 0x060007ffu, 0x0000003fu, 74},
    {e_domain::vu_upper, "clip", 0x07e007ffu, 0x01c001ffu, 75},
    {e_domain::vu_upper, "ftoi0", 0x060007ffu, 0x0000017cu, 77},
    {e_domain::vu_upper, "itof0", 0x060007ffu, 0x0000013cu, 81},
    {e_domain::vu_upper, "ftoi4", 0x060007ffu, 0x0000017du, 78},
    {e_domain::vu_upper, "itof4", 0x060007ffu, 0x0000013du, 82},
    {e_domain::vu_upper, "ftoi12", 0x060007ffu, 0x0000017eu, 79},
    {e_domain::vu_upper, "itof12", 0x060007ffu, 0x0000013eu, 83},
    {e_domain::vu_upper, "ftoi15", 0x060007ffu, 0x0000017fu, 80},
    {e_domain::vu_upper, "itof15", 0x060007ffu, 0x0000013fu, 84},
    {e_domain::vu_upper, "madd", 0x0600003fu, 0x00000029u, 85},
    {e_domain::vu_upper, "maddi", 0x061f003fu, 0x00000023u, 86},
    {e_domain::vu_upper, "maddq", 0x061f003fu, 0x00000021u, 87},
    {e_domain::vu_upper, "maddx", 0x0600003fu, 0x00000008u, 88},
    {e_domain::vu_upper, "maddy", 0x0600003fu, 0x00000009u, 88},
    {e_domain::vu_upper, "maddz", 0x0600003fu, 0x0000000au, 88},
    {e_domain::vu_upper, "maddw", 0x0600003fu, 0x0000000bu, 88},
    {e_domain::vu_upper, "madda", 0x060007ffu, 0x000002bdu, 89},
    {e_domain::vu_upper, "maddai", 0x061f07ffu, 0x0000023fu, 90},
    {e_domain::vu_upper, "maddaq", 0x061f07ffu, 0x0000023du, 91},
    {e_domain::vu_upper, "maddax", 0x060007ffu, 0x000000bcu, 92},
    {e_domain::vu_upper, "madday", 0x060007ffu, 0x000000bdu, 92},
    {e_domain::vu_upper, "maddaz", 0x060007ffu, 0x000000beu, 92},
    {e_domain::vu_upper, "maddaw", 0x060007ffu, 0x000000bfu, 92},
    {e_domain::vu_upper, "max", 0x0600003fu, 0x0000002bu, 93},
    {e_domain::vu_upper, "maxi", 0x061f003fu, 0x0000001du, 94},
    {e_domain::vu_upper, "maxx", 0x0600003fu, 0x00000010u, 95},
    {e_domain::vu_upper, "maxy", 0x0600003fu, 0x00000011u, 95},
    {e_domain::vu_upper, "maxz", 0x0600003fu, 0x00000012u, 95},
    {e_domain::vu_upper, "maxw", 0x0600003fu, 0x00000013u, 95},
    {e_domain::vu_upper, "mini", 0x0600003fu, 0x0000002fu, 96},
    {e_domain::vu_upper, "minii", 0x061f003fu, 0x0000001fu, 97},
    {e_domain::vu_upper, "minix", 0x0600003fu, 0x00000014u, 98},
    {e_domain::vu_upper, "miniy", 0x0600003fu, 0x00000015u, 98},
    {e_domain::vu_upper, "miniz", 0x0600003fu, 0x00000016u, 98},
    {e_domain::vu_upper, "miniw", 0x0600003fu, 0x00000017u, 98},
    {e_domain::vu_upper, "msub", 0x0600003fu, 0x0000002du, 99},
    {e_domain::vu_upper, "msubi", 0x061f003fu, 0x00000027u, 100},
    {e_domain::vu_upper, "msubq", 0x061f003fu, 0x00000025u, 101},
    {e_domain::vu_upper, "msubx", 0x0600003fu, 0x0000000cu, 102},
    {e_domain::vu_upper, "msuby", 0x0600003fu, 0x0000000du, 102},
    {e_domain::vu_upper, "msubz", 0x0600003fu, 0x0000000eu, 102},
    {e_domain::vu_upper, "msubw", 0x0600003fu, 0x0000000fu, 102},
    {e_domain::vu_upper, "msuba", 0x060007ffu, 0x000002fdu, 103},
    {e_domain::vu_upper, "msubai", 0x061f07ffu, 0x0000027fu, 104},
    {e_domain::vu_upper, "msubaq", 0x061f07ffu, 0x0000027du, 105},
    {e_domain::vu_upper, "msubax", 0x060007ffu, 0x000000fcu, 106},
    {e_domain::vu_upper, "msubay", 0x060007ffu, 0x000000fdu, 106},
    {e_domain::vu_upper, "msubaz", 0x060007ffu, 0x000000feu, 106},
    {e_domain::vu_upper, "msubaw", 0x060007ffu, 0x000000ffu, 106},
    {e_domain::vu_upper, "mul", 0x0600003fu, 0x0000002au, 107},
    {e_domain::vu_upper, "muli", 0x061f003fu, 0x0000001eu, 108},
    {e_domain::vu_upper, "mulq", 0x061f003fu, 0x0000001cu, 109},
    {e_domain::vu_upper, "mulx", 0x0600003fu, 0x00000018u, 110},
    {e_domain::vu_upper, "muly", 0x0600003fu, 0x00000019u, 110},
    {e_domain::vu_upper, "mulz", 0x0600003fu, 0x0000001au, 110},
    {e_domain::vu_upper, "mulw", 0x0600003fu, 0x0000001bu, 110},
    {e_domain::vu_upper, "mula", 0x060007ffu, 0x000002beu, 111},
    {e_domain::vu_upper, "mulai", 0x061f07ffu, 0x000001feu, 112},
    {e_domain::vu_upper, "mulaq", 0x061f07ffu, 0x000001fcu, 113},
    {e_domain::vu_upper, "mulax", 0x060007ffu, 0x000001bcu, 114},
    {e_domain::vu_upper, "mulay", 0x060007ffu, 0x000001bdu, 114},
    {e_domain::vu_upper, "mulaz", 0x060007ffu, 0x000001beu, 114},
    {e_domain::vu_upper, "mulaw", 0x060007ffu, 0x000001bfu, 114},
    {e_domain::vu_upper, "nop", 0x07ffffffu, 0x000002ffu, 115},
    {e_domain::vu_upper, "opmula", 0x07e007ffu, 0x01c002feu, 116},
    {e_domain::vu_upper, "opmsub", 0x07e0003fu, 0x01c0002eu, 117},
    {e_domain::vu_upper, "sub", 0x0600003fu, 0x0000002cu, 118},
    {e_domain::vu_upper, "subi", 0x061f003fu, 0x00000026u, 119},
    {e_domain::vu_upper, "subq", 0x061f003fu, 0x00000024u, 120},
    {e_domain::vu_upper, "subx", 0x0600003fu, 0x00000004u, 121},
    {e_domain::vu_upper, "suby", 0x0600003fu, 0x00000005u, 121},
    {e_domain::vu_upper, "subz", 0x0600003fu, 0x00000006u, 121},
    {e_domain::vu_upper, "subw", 0x0600003fu, 0x00000007u, 121},
    {e_domain::vu_upper, "suba", 0x060007ffu, 0x000002fcu, 122},
    {e_domain::vu_upper, "subai", 0x061f07ffu, 0x0000027eu, 123},
    {e_domain::vu_upper, "subaq", 0x061f07ffu, 0x0000027cu, 124},
    {e_domain::vu_upper, "subax", 0x060007ffu, 0x0000007cu, 125},
    {e_domain::vu_upper, "subay", 0x060007ffu, 0x0000007du, 125},
    {e_domain::vu_upper, "subaz", 0x060007ffu, 0x0000007eu, 125},
    {e_domain::vu_upper, "subaw", 0x060007ffu, 0x0000007fu, 125},
    {e_domain::vu_lower, "b", 0xfffff800u, 0x40000000u, 127},
    {e_domain::vu_lower, "bal", 0xffe0f800u, 0x42000000u, 128},
    {e_domain::vu_lower, "div", 0xfe0007ffu, 0x800003bcu, 129},
    {e_domain::vu_lower, "eatan", 0xff9f07ffu, 0x800007fdu, 130},
    {e_domain::vu_lower, "eatanxy", 0xffff07ffu, 0x8180077cu, 132},
    {e_domain::vu_lower, "eatanxz", 0xffff07ffu, 0x8140077du, 134},
    {e_domain::vu_lower, "eexp", 0xff9f07ffu, 0x800007feu, 136},
    {e_domain::vu_lower, "eleng", 0xffff07ffu, 0x81c0073eu, 137},
    {e_domain::vu_lower, "ercpr", 0xff9f07ffu, 0x800007beu, 138},
    {e_domain::vu_lower, "erleng", 0xffff07ffu, 0x81c0073fu, 139},
    {e_domain::vu_lower, "ersadd", 0xffff07ffu, 0x81c0073du, 140},
    {e_domain::vu_lower, "ersqrt", 0xff9f07ffu, 0x800007bdu, 141},
    {e_domain::vu_lower, "esadd", 0xffff07ffu, 0x81c0073cu, 142},
    {e_domain::vu_lower, "esin", 0xff9f07ffu, 0x800007fcu, 143},
    {e_domain::vu_lower, "esqrt", 0xff9f07ffu, 0x800007bcu, 144},
    {e_domain::vu_lower, "esum", 0xffff07ffu, 0x81e0077eu, 145},
    {e_domain::vu_lower, "iadd", 0xffe0003fu, 0x80000030u, 158},
    {e_domain::vu_lower, "iaddiu", 0xfe000000u, 0x10000000u, 160},
    {e_domain::vu_lower, "iand", 0xffe0003fu, 0x80000034u, 161},
    {e_domain::vu_lower, "ibeq", 0xffe00000u, 0x50000000u, 162},
    {e_domain::vu_lower, "ibgez", 0xffff0000u, 0x5e000000u, 163},
    {e_domain::vu_lower, "ibgtz", 0xffff0000u, 0x5a000000u, 164},
    {e_domain::vu_lower, "iblez", 0xffff0000u, 0x5c000000u, 165},
    {e_domain::vu_lower, "ibltz", 0xffff0000u, 0x58000000u, 166},
    {e_domain::vu_lower, "ibne", 0xffe00000u, 0x52000000u, 167},
    {e_domain::vu_lower, "ilw", 0xfe000000u, 0x08000000u, 168},
    {e_domain::vu_lower, "ilwr", 0xfe0007ffu, 0x800003feu, 169},
    {e_domain::vu_lower, "ior", 0xffe0003fu, 0x80000035u, 170},
    {e_domain::vu_lower, "isub", 0xffe0003fu, 0x80000031u, 171},
    {e_domain::vu_lower, "isubiu", 0xfe000000u, 0x12000000u, 172},
    {e_domain::vu_lower, "isw", 0xfe000000u, 0x0a000000u, 173},
    {e_domain::vu_lower, "iswr", 0xfe0007ffu, 0x800003ffu, 174},
    {e_domain::vu_lower, "lq", 0xfe000000u, 0x00000000u, 177},
    {e_domain::vu_lower, "lqd", 0xfe0007ffu, 0x8000037eu, 178},
    {e_domain::vu_lower, "lqi", 0xfe0007ffu, 0x8000037cu, 179},
    {e_domain::vu_lower, "mfir", 0xfe0007ffu, 0x800003fdu, 180},
    {e_domain::vu_lower, "mfp", 0xfe00ffffu, 0x8000067cu, 181},
    {e_domain::vu_lower, "move", 0xfe0007ffu, 0x8000033cu, 182},
    {e_domain::vu_lower, "mr32", 0xfe0007ffu, 0x8000033du, 183},
    {e_domain::vu_lower, "mtir", 0xff8007ffu, 0x800003fcu, 184},
    {e_domain::vu_lower, "rsqrt", 0xfe0007ffu, 0x800003beu, 188},
    {e_domain::vu_lower, "sq", 0xfe000000u, 0x02000000u, 190},
    {e_domain::vu_lower, "sqd", 0xfe0007ffu, 0x8000037fu, 191},
    {e_domain::vu_lower, "sqi", 0xfe0007ffu, 0x8000037du, 192},
    {e_domain::vu_lower, "sqrt", 0xfe60ffffu, 0x800003bdu, 193},
    {e_domain::vu_lower, "jalr", 0xffe007ffu, 0x4a000000u, 175},
    {e_domain::vu_lower, "jr", 0xffff07ffu, 0x48000000u, 176},
    {e_domain::vu_lower, "rinit", 0xff9f07ffu, 0x8000043eu, 186},
    {e_domain::vu_lower, "rnext", 0xfe00ffffu, 0x8000043cu, 187},
    {e_domain::vu_lower, "waitp", 0xffffffffu, 0x800007bfu, 194},
    {e_domain::vu_lower, "waitq", 0xffffffffu, 0x800003bfu, 195},
    {e_domain::vu_lower, "iaddi", 0xffe0003fu, 0x80000032u, 159},
    {e_domain::cop2_macro, "vabs", 0xfe0007ffu, 0x4a0001fdu, 240},
    {e_domain::cop2_macro, "vadd", 0xfe00003fu, 0x4a000028u, 241},
    {e_domain::cop2_macro, "vaddi", 0xfe1f003fu, 0x4a000022u, 242},
    {e_domain::cop2_macro, "vaddq", 0xfe1f003fu, 0x4a000020u, 243},
    {e_domain::cop2_macro, "vaddx", 0xfe00003fu, 0x4a000000u, 244},
    {e_domain::cop2_macro, "vaddy", 0xfe00003fu, 0x4a000001u, 244},
    {e_domain::cop2_macro, "vaddz", 0xfe00003fu, 0x4a000002u, 244},
    {e_domain::cop2_macro, "vaddw", 0xfe00003fu, 0x4a000003u, 244},
    {e_domain::cop2_macro, "vadda", 0xfe0007ffu, 0x4a0002bcu, 245},
    {e_domain::cop2_macro, "vaddai", 0xfe1f07ffu, 0x4a00023eu, 246},
    {e_domain::cop2_macro, "vaddaq", 0xfe1f07ffu, 0x4a00023cu, 247},
    {e_domain::cop2_macro, "vaddax", 0xfe0007ffu, 0x4a00003cu, 248},
    {e_domain::cop2_macro, "vadday", 0xfe0007ffu, 0x4a00003du, 248},
    {e_domain::cop2_macro, "vaddaz", 0xfe0007ffu, 0x4a00003eu, 248},
    {e_domain::cop2_macro, "vaddaw", 0xfe0007ffu, 0x4a00003fu, 248},
    {e_domain::cop2_macro, "vcallms", 0xffe0003fu, 0x4a000038u, 249},
    {e_domain::cop2_macro, "vclipw", 0xffe007ffu, 0x4bc001ffu, 251},
    {e_domain::cop2_macro, "vdiv", 0xfe0007ffu, 0x4a0003bcu, 252},
    {e_domain::cop2_macro, "vftoi0", 0xfe0007ffu, 0x4a00017cu, 253},
    {e_domain::cop2_macro, "vftoi4", 0xfe0007ffu, 0x4a00017du, 254},
    {e_domain::cop2_macro, "vftoi12", 0xfe0007ffu, 0x4a00017eu, 255},
    {e_domain::cop2_macro, "vftoi15", 0xfe0007ffu, 0x4a00017fu, 256},
    {e_domain::cop2_macro, "viadd", 0xffe0003fu, 0x4a000030u, 257},
    {e_domain::cop2_macro, "viand", 0xffe0003fu, 0x4a000034u, 259},
    {e_domain::cop2_macro, "vilwr", 0xfe0007ffu, 0x4a0003feu, 260},
    {e_domain::cop2_macro, "vior", 0xffe0003fu, 0x4a000035u, 261},
    {e_domain::cop2_macro, "visub", 0xffe0003fu, 0x4a000031u, 262},
    {e_domain::cop2_macro, "viswr", 0xfe0007ffu, 0x4a0003ffu, 263},
    {e_domain::cop2_macro, "vitof0", 0xfe0007ffu, 0x4a00013cu, 264},
    {e_domain::cop2_macro, "vitof4", 0xfe0007ffu, 0x4a00013du, 265},
    {e_domain::cop2_macro, "vitof12", 0xfe0007ffu, 0x4a00013eu, 266},
    {e_domain::cop2_macro, "vitof15", 0xfe0007ffu, 0x4a00013fu, 267},
    {e_domain::cop2_macro, "vlqd", 0xfe0007ffu, 0x4a00037eu, 268},
    {e_domain::cop2_macro, "vlqi", 0xfe0007ffu, 0x4a00037cu, 269},
    {e_domain::cop2_macro, "vmadd", 0xfe00003fu, 0x4a000029u, 270},
    {e_domain::cop2_macro, "vmaddi", 0xfe1f003fu, 0x4a000023u, 271},
    {e_domain::cop2_macro, "vmaddq", 0xfe1f003fu, 0x4a000021u, 272},
    {e_domain::cop2_macro, "vmaddx", 0xfe00003fu, 0x4a000008u, 273},
    {e_domain::cop2_macro, "vmaddy", 0xfe00003fu, 0x4a000009u, 273},
    {e_domain::cop2_macro, "vmaddz", 0xfe00003fu, 0x4a00000au, 273},
    {e_domain::cop2_macro, "vmaddw", 0xfe00003fu, 0x4a00000bu, 273},
    {e_domain::cop2_macro, "vmadda", 0xfe0007ffu, 0x4a0002bdu, 274},
    {e_domain::cop2_macro, "vmaddai", 0xfe1f07ffu, 0x4a00023fu, 275},
    {e_domain::cop2_macro, "vmaddaq", 0xfe1f07ffu, 0x4a00023du, 276},
    {e_domain::cop2_macro, "vmaddax", 0xfe0007ffu, 0x4a0000bcu, 277},
    {e_domain::cop2_macro, "vmadday", 0xfe0007ffu, 0x4a0000bdu, 277},
    {e_domain::cop2_macro, "vmaddaz", 0xfe0007ffu, 0x4a0000beu, 277},
    {e_domain::cop2_macro, "vmaddaw", 0xfe0007ffu, 0x4a0000bfu, 277},
    {e_domain::cop2_macro, "vmax", 0xfe00003fu, 0x4a00002bu, 278},
    {e_domain::cop2_macro, "vmaxi", 0xfe1f003fu, 0x4a00001du, 279},
    {e_domain::cop2_macro, "vmaxx", 0xfe00003fu, 0x4a000010u, 280},
    {e_domain::cop2_macro, "vmaxy", 0xfe00003fu, 0x4a000011u, 280},
    {e_domain::cop2_macro, "vmaxz", 0xfe00003fu, 0x4a000012u, 280},
    {e_domain::cop2_macro, "vmaxw", 0xfe00003fu, 0x4a000013u, 280},
    {e_domain::cop2_macro, "vmfir", 0xfe0007ffu, 0x4a0003fdu, 281},
    {e_domain::cop2_macro, "vmini", 0xfe00003fu, 0x4a00002fu, 282},
    {e_domain::cop2_macro, "vminii", 0xfe1f003fu, 0x4a00001fu, 283},
    {e_domain::cop2_macro, "vminix", 0xfe00003fu, 0x4a000014u, 284},
    {e_domain::cop2_macro, "vminiy", 0xfe00003fu, 0x4a000015u, 284},
    {e_domain::cop2_macro, "vminiz", 0xfe00003fu, 0x4a000016u, 284},
    {e_domain::cop2_macro, "vminiw", 0xfe00003fu, 0x4a000017u, 284},
    {e_domain::cop2_macro, "vmove", 0xfe0007ffu, 0x4a00033cu, 285},
    {e_domain::cop2_macro, "vmr32", 0xfe0007ffu, 0x4a00033du, 286},
    {e_domain::cop2_macro, "vmsub", 0xfe00003fu, 0x4a00002du, 287},
    {e_domain::cop2_macro, "vmsubi", 0xfe1f003fu, 0x4a000027u, 288},
    {e_domain::cop2_macro, "vmsubq", 0xfe1f003fu, 0x4a000025u, 289},
    {e_domain::cop2_macro, "vmsubx", 0xfe00003fu, 0x4a00000cu, 290},
    {e_domain::cop2_macro, "vmsuby", 0xfe00003fu, 0x4a00000du, 290},
    {e_domain::cop2_macro, "vmsubz", 0xfe00003fu, 0x4a00000eu, 290},
    {e_domain::cop2_macro, "vmsubw", 0xfe00003fu, 0x4a00000fu, 290},
    {e_domain::cop2_macro, "vmsuba", 0xfe0007ffu, 0x4a0002fdu, 291},
    {e_domain::cop2_macro, "vmsubai", 0xfe1f07ffu, 0x4a00027fu, 292},
    {e_domain::cop2_macro, "vmsubaq", 0xfe1f07ffu, 0x4a00027du, 293},
    {e_domain::cop2_macro, "vmsubax", 0xfe0007ffu, 0x4a0000fcu, 294},
    {e_domain::cop2_macro, "vmsubay", 0xfe0007ffu, 0x4a0000fdu, 294},
    {e_domain::cop2_macro, "vmsubaz", 0xfe0007ffu, 0x4a0000feu, 294},
    {e_domain::cop2_macro, "vmsubaw", 0xfe0007ffu, 0x4a0000ffu, 294},
    {e_domain::cop2_macro, "vmtir", 0xff8007ffu, 0x4a0003fcu, 295},
    {e_domain::cop2_macro, "vmul", 0xfe00003fu, 0x4a00002au, 296},
    {e_domain::cop2_macro, "vmuli", 0xfe1f003fu, 0x4a00001eu, 297},
    {e_domain::cop2_macro, "vmulq", 0xfe1f003fu, 0x4a00001cu, 298},
    {e_domain::cop2_macro, "vmulx", 0xfe00003fu, 0x4a000018u, 299},
    {e_domain::cop2_macro, "vmuly", 0xfe00003fu, 0x4a000019u, 299},
    {e_domain::cop2_macro, "vmulz", 0xfe00003fu, 0x4a00001au, 299},
    {e_domain::cop2_macro, "vmulw", 0xfe00003fu, 0x4a00001bu, 299},
    {e_domain::cop2_macro, "vmula", 0xfe0007ffu, 0x4a0002beu, 300},
    {e_domain::cop2_macro, "vmulai", 0xfe1f07ffu, 0x4a0001feu, 301},
    {e_domain::cop2_macro, "vmulaq", 0xfe1f07ffu, 0x4a0001fcu, 302},
    {e_domain::cop2_macro, "vmulax", 0xfe0007ffu, 0x4a0001bcu, 303},
    {e_domain::cop2_macro, "vmulay", 0xfe0007ffu, 0x4a0001bdu, 303},
    {e_domain::cop2_macro, "vmulaz", 0xfe0007ffu, 0x4a0001beu, 303},
    {e_domain::cop2_macro, "vmulaw", 0xfe0007ffu, 0x4a0001bfu, 303},
    {e_domain::cop2_macro, "vnop", 0xffffffffu, 0x4a0002ffu, 304},
    {e_domain::cop2_macro, "vopmula", 0xffe007ffu, 0x4bc002feu, 305},
    {e_domain::cop2_macro, "vopmsub", 0xffe0003fu, 0x4bc0002eu, 306},
    {e_domain::cop2_macro, "vrget", 0xfe00ffffu, 0x4a00043du, 307},
    {e_domain::cop2_macro, "vrinit", 0xff9f07ffu, 0x4a00043eu, 308},
    {e_domain::cop2_macro, "vrnext", 0xfe00ffffu, 0x4a00043cu, 309},
    {e_domain::cop2_macro, "vrsqrt", 0xfe0007ffu, 0x4a0003beu, 310},
    {e_domain::cop2_macro, "vrxor", 0xff9f07ffu, 0x4a00043fu, 311},
    {e_domain::cop2_macro, "vsqd", 0xfe0007ffu, 0x4a00037fu, 312},
    {e_domain::cop2_macro, "vsqi", 0xfe0007ffu, 0x4a00037du, 313},
    {e_domain::cop2_macro, "vsqrt", 0xfe60ffffu, 0x4a0003bdu, 314},
    {e_domain::cop2_macro, "vsub", 0xfe00003fu, 0x4a00002cu, 315},
    {e_domain::cop2_macro, "vsubi", 0xfe1f003fu, 0x4a000026u, 316},
    {e_domain::cop2_macro, "vsubq", 0xfe1f003fu, 0x4a000024u, 317},
    {e_domain::cop2_macro, "vsubx", 0xfe00003fu, 0x4a000004u, 318},
    {e_domain::cop2_macro, "vsuby", 0xfe00003fu, 0x4a000005u, 318},
    {e_domain::cop2_macro, "vsubz", 0xfe00003fu, 0x4a000006u, 318},
    {e_domain::cop2_macro, "vsubw", 0xfe00003fu, 0x4a000007u, 318},
    {e_domain::cop2_macro, "vsuba", 0xfe0007ffu, 0x4a0002fcu, 319},
    {e_domain::cop2_macro, "vsubai", 0xfe1f07ffu, 0x4a00027eu, 320},
    {e_domain::cop2_macro, "vsubaq", 0xfe1f07ffu, 0x4a00027cu, 321},
    {e_domain::cop2_macro, "vsubax", 0xfe0007ffu, 0x4a00007cu, 322},
    {e_domain::cop2_macro, "vsubay", 0xfe0007ffu, 0x4a00007du, 322},
    {e_domain::cop2_macro, "vsubaz", 0xfe0007ffu, 0x4a00007eu, 322},
    {e_domain::cop2_macro, "vsubaw", 0xfe0007ffu, 0x4a00007fu, 322},
    {e_domain::cop2_macro, "vwaitq", 0xffffffffu, 0x4a0003bfu, 323},
    {e_domain::cop2_macro, "vcallmsr", 0xffffffffu, 0x4a00d839u, 250},
    {e_domain::cop2_macro, "viaddi", 0xffe0003fu, 0x4a000032u, 258},
    {e_domain::vu_lower, "rget", 0xfe00ffffu, 0x8000043du, 185},
    {e_domain::vu_lower, "rxor", 0xff9f07ffu, 0x8000043fu, 189},
    {e_domain::vu_lower, "xitop", 0xffe0ffffu, 0x800006bdu, 197},
    {e_domain::vu_lower, "xtop", 0xffe0ffffu, 0x800006bcu, 198},
    {e_domain::vu_lower, "xgkick", 0xffff07ffu, 0x800006fcu, 196},
    {e_domain::vu_lower, "fcand", 0xff000000u, 0x24000000u, 146},
    {e_domain::vu_lower, "fceq", 0xff000000u, 0x20000000u, 147},
    {e_domain::vu_lower, "fcor", 0xff000000u, 0x26000000u, 149},
    {e_domain::vu_lower, "fcset", 0xff000000u, 0x22000000u, 150},
    {e_domain::vu_lower, "fcget", 0xffe0ffffu, 0x38000000u, 148},
    {e_domain::vu_lower, "fmand", 0xffe007ffu, 0x34000000u, 151},
    {e_domain::vu_lower, "fmeq", 0xffe007ffu, 0x30000000u, 152},
    {e_domain::vu_lower, "fmor", 0xffe007ffu, 0x36000000u, 153},
    {e_domain::vu_lower, "fsand", 0xffc0f800u, 0x2c000000u, 154},
    {e_domain::vu_lower, "fseq", 0xffc0f800u, 0x28000000u, 155},
    {e_domain::vu_lower, "fsor", 0xffc0f800u, 0x2e000000u, 156},
    {e_domain::vu_lower, "fsset", 0xffdff800u, 0x2a000000u, 157},
};

constexpr e_spec_constraint specified_encoding_fields(const s_instruction& instruction,
    std::uint32_t word)
{
    for (const auto& row : specified_encodings)
    {
        if (instruction.domain == row.domain && instruction.name == row.name)
        {
            return (word & row.mask) == row.value
                ? e_spec_constraint::matches : e_spec_constraint::outside;
        }
    }
    return e_spec_constraint::no_observation;
}

// EE-VU pp.18,32 and instruction diagrams. Five encoded bits
// identify VI operands even though only sixteen ordinary registers
// are specified. Do not silently erase the fifth bit when auditing.
// A synthetic implicit VI1 is not an encoded field.
constexpr std::uint32_t specified_vu_vi_high_mask(const s_instruction& ins)
{
    if (ins.domain == e_domain::r5900)
    {
        return 0;
    }
    std::uint32_t result = 0;
    for (const auto& operand : instruction_operands(ins))
    {
        if (operand.kind == e_operand_kind::vi && operand.name != "vi1" &&
            operand.first.width == 4 &&
            (operand.first.lsb == 6 || operand.first.lsb == 11 || operand.first.lsb == 16))
        {
            result |= std::uint32_t{1} << (operand.first.lsb + 4u);
        }
    }
    return result;
}

constexpr e_spec_constraint specified_vu_vi_range(const s_instruction& ins,
    std::uint32_t word)
{
    const auto high = specified_vu_vi_high_mask(ins);
    if (high == 0)
    {
        return e_spec_constraint::no_observation;
    }
    return (word & high) != 0 ? e_spec_constraint::outside : e_spec_constraint::matches;
}

// Coverage distinguishes the pinned selector, independently reviewed
// fixed fields, source-described operand bits, and still unclassified
// bit positions. Operand metadata is not primary legality evidence.
struct s_vu_encoding_coverage
{
    std::uint32_t selector_mask{}, primary_mask{}, primary_value{}, operand_mask{},
        control_mask{}, unclassified_mask{}, vi_high_mask{};
    unsigned printed_page{};
    bool primary_opcode_reviewed{};
};

constexpr std::uint32_t vu_encoding_bit_mask(s_bits field)
{
    if (field.width == 0 || field.lsb >= 32 || field.width > 32 - field.lsb)
    {
        return 0;
    }
    return field.width == 32 ? 0xffffffffu :
        ((std::uint32_t{1} << field.width) - 1u) << field.lsb;
}

constexpr std::optional<s_vu_encoding_coverage> vu_encoding_coverage(const s_instruction& ins)
{
    if (ins.domain == e_domain::r5900)
    {
        return {};
    }
    s_vu_encoding_coverage result{};
    result.selector_mask = ins.mask;
    if (ins.domain == e_domain::vu_upper)
    {
        // EE-VU p.61: bits 63:59 are control, bits 58:57 fixed zero.
        result.control_mask = 0xf8000000u;
        result.primary_mask = 0x06000000u;
        result.printed_page = 61;
    }
    if (ins.destination_mask)
    {
        result.operand_mask = 0x01e00000u;
    }
    for (const auto& operand : instruction_operands(ins))
    {
        if (operand.kind == e_operand_kind::vi && operand.name == "vi1")
        {
            continue; // implicit destination has no raw field
        }
        result.operand_mask |= vu_encoding_bit_mask(operand.first) |
            vu_encoding_bit_mask(operand.second) | vu_encoding_bit_mask(operand.component_bits);
    }
    for (const auto& row : specified_encodings)
    {
        if (row.domain == ins.domain && row.name == ins.name)
        {
            result.primary_mask |= row.mask;
            result.primary_value = row.value;
            result.printed_page = row.printed_page;
            result.primary_opcode_reviewed = true;
            break;
        }
    }
    result.vi_high_mask = specified_vu_vi_high_mask(ins);
    result.unclassified_mask = ~(result.selector_mask | result.primary_mask |
        result.operand_mask | result.control_mask | result.vi_high_mask);
    return result;
}

// EE-VU pp.168–169: integer loads select exactly one lane.
// A nonmatching mask is outside the specified operand subset,
// not a prediction of hardware exception or observed alias behavior.
constexpr e_spec_constraint specified_vu_operand_fields(const s_instruction& ins,
    std::uint32_t word)
{
    if ((ins.domain == e_domain::vu_lower && (ins.name == "ilw" || ins.name == "ilwr")) ||
        (ins.domain == e_domain::cop2_macro && ins.name == "vilwr"))
    {
        const auto mask = (word >> 21u) & 15u;
        return mask == 1u || mask == 2u || mask == 4u || mask == 8u ?
            e_spec_constraint::matches : e_spec_constraint::outside;
    }
    return e_spec_constraint::no_observation;
}

constexpr e_spec_constraint specified_fcr_index(bool write, unsigned index)
{
    // EE-ISA v6.0, pp.353–354.
    return index == 31u || (!write && index == 0u)
        ? e_spec_constraint::matches : e_spec_constraint::outside;
}

constexpr e_spec_constraint specified_wired_value(std::uint32_t value)
{
    // EE-CORE v6.0, p.68; outside is not a predicted exception.
    return value <= 47u ? e_spec_constraint::matches : e_spec_constraint::outside;
}

constexpr e_spec_constraint specified_vu_unit(const s_instruction& instruction, e_vu_unit unit)
{
    if (instruction.domain == e_domain::cop2_macro)
    {
        return unit == e_vu_unit::vu0 ? e_spec_constraint::matches : e_spec_constraint::outside;
    }
    if (instruction.domain == e_domain::vu_upper)
    {
        return e_spec_constraint::matches;
    }
    if (instruction.domain != e_domain::vu_lower)
    {
        return e_spec_constraint::no_observation;
    }
    // EE-VU v6.0 pp.20, 181, 194, 196–198.
    const auto name = instruction.name;
    if (name == "xitop")
    {
        return e_spec_constraint::matches;
    }
    if (name == "mfp" || name == "waitp" || name == "xgkick" || name == "xtop" ||
        name == "esadd" || name == "ersadd" || name == "eleng" || name == "erleng" ||
        name == "eatanxy" || name == "eatanxz" || name == "esum" || name == "ercpr" ||
        name == "esqrt" || name == "ersqrt" || name == "esin" || name == "eatan" || name == "eexp")
    {
        return unit == e_vu_unit::vu1 ? e_spec_constraint::matches : e_spec_constraint::outside;
    }
    return e_spec_constraint::no_observation;
}

constexpr std::uint32_t specified_xitop(e_vu_unit unit, std::uint32_t itop)
{
    // EE-VU v6.0 p.197.
    return itop & (unit == e_vu_unit::vu0 ? 0xffu : 0x3ffu);
}

constexpr e_spec_constraint specified_vu_e_delay(const s_instruction& instruction, bool e_delay)
{
    // EE-VU v6.0 p.54, pp.175–176, 196–198.
    const auto name = instruction.name;
    if (instruction.domain == e_domain::vu_lower &&
        (name == "xgkick" || name == "xitop" || name == "xtop" ||
         name == "b" || name == "bal" || name == "jr" || name == "jalr" ||
         name == "ibeq" || name == "ibne" || name == "ibgez" ||
         name == "ibgtz" || name == "iblez" || name == "ibltz" ||
         name == "ilw" || name == "ilwr" || name == "isw" || name == "iswr" ||
         name == "lq" || name == "lqi" || name == "lqd" ||
         name == "sq" || name == "sqi" || name == "sqd"))
    {
        return e_delay ? e_spec_constraint::outside : e_spec_constraint::matches;
    }
    return e_spec_constraint::no_observation;
}

// Field-position projection only, not a debug or launch simulator.
// Bits 26:25 must be zero; I selects literal lower data, not an opcode.
struct s_spec_vu_pair_control
{
    bool literal, end, macro_release, debug_break, debug_halt;
    bool reserved_zero;
};

constexpr s_spec_vu_pair_control specified_vu_pair_control(std::uint32_t upper)
{
    return {(upper & 0x80000000u) != 0, (upper & 0x40000000u) != 0,
        (upper & 0x20000000u) != 0, (upper & 0x10000000u) != 0,
        (upper & 0x08000000u) != 0, (upper & 0x06000000u) == 0};
}

struct s_vu_encoding_audit
{
    s_decoded decoded;
    e_spec_constraint fixed_fields, operands, vi_range, unit, e_delay;
    std::uint32_t raw_vi_high_bits;
};

constexpr s_vu_encoding_audit audit_vu_encoding(e_domain domain,
    std::uint32_t word,e_vu_unit unit,bool e_delay = false)
{
    using status = e_spec_constraint;
    const auto decoded = decode(domain,word);
    s_vu_encoding_audit result{decoded,status::no_observation,status::no_observation,
        status::no_observation,status::no_observation,status::no_observation,0};
    if (domain == e_domain::r5900 || !decoded.instruction)
    {
        return result;
    }
    const auto& ins = *decoded.instruction;
    result.fixed_fields = specified_encoding_fields(ins,word);
    result.operands = specified_vu_operand_fields(ins,word);
    result.vi_range = specified_vu_vi_range(ins,word);
    result.unit = specified_vu_unit(ins,unit);
    // EE-VU pp.20,37–38: other listed ordinary lower operations
    // are common to both units; the scoped helper retains its contract.
    if (ins.domain == e_domain::vu_lower && result.unit == status::no_observation)
    {
        result.unit = status::matches;
    }
    result.e_delay = specified_vu_e_delay(ins,e_delay);
    result.raw_vi_high_bits = word & specified_vu_vi_high_mask(ins);
    return result;
}

// EE-CORE v6.0 p.67: input is the extracted 12-bit MASK, not raw PageMask.
// A zero return means an unspecified ordinary page size, not a zero-byte page.
constexpr std::uint32_t specified_tlb_page_bytes(std::uint32_t mask)
{
    switch (mask)
    {
    case 0x000u: return 0x1000u;
    case 0x003u: return 0x4000u;
    case 0x00fu: return 0x10000u;
    case 0x03fu: return 0x40000u;
    case 0x0ffu: return 0x100000u;
    case 0x3ffu: return 0x400000u;
    case 0xfffu: return 0x1000000u;
    default: return 0;
    }
}

// EE-CORE v6.0 p.65: both G flags are required for ASID bypass.
constexpr bool specified_tlb_global(std::uint32_t entry_lo0, std::uint32_t entry_lo1)
{
    return (entry_lo0 & entry_lo1 & 1u) != 0;
}

constexpr e_spec_constraint specified_tlb_cache_mode(unsigned mode)
{
    // EE-CORE v6.0 pp.65,124: ordinary mapping C field.
    return mode == 2u || mode == 3u || mode == 7u
        ? e_spec_constraint::matches : e_spec_constraint::outside;
}

// EE-CORE v6.0 pp.67,125,140: local configuration only.
// No claim about overlapping TLB entries, permissions or reserved-bit writes.
constexpr e_spec_constraint specified_spram_mapping(std::uint32_t virtual_base,
    std::uint32_t mask, std::uint32_t entry_lo0, std::uint32_t entry_lo1)
{
    if ((entry_lo0 & 0x80000000u) == 0)
    {
        return e_spec_constraint::no_observation;
    }
    return (virtual_base & 0x3fffu) == 0 && mask == 0 &&
        ((entry_lo0 ^ entry_lo1) & 6u) == 0
        ? e_spec_constraint::matches : e_spec_constraint::outside;
}

// EE-VU v6.0 pp.44–46, sections 3.4.1–3.4.4.
// Caller supplies lanes read and still pending from earlier instructions
// for one VF register, not the two halves of the same instruction pair.
constexpr bool specified_vu_micro_vf_read_stall(unsigned reg,
    unsigned pending_lanes, unsigned read_lanes)
{
    return reg > 0 && reg < 32 && (pending_lanes & read_lanes & 15u) != 0;
}

enum class e_spec_vu_write_source { none, lower, upper, cop2_transfer };

// Applies to actual simultaneous writes to the same register, independent
// of overlapping lanes. Caller resolves whether a write really occurs.
constexpr e_spec_vu_write_source specified_vu_write_source(bool lower,
    bool upper, bool cop2_transfer)
{
    return cop2_transfer ? e_spec_vu_write_source::cop2_transfer :
        upper ? e_spec_vu_write_source::upper :
        lower ? e_spec_vu_write_source::lower : e_spec_vu_write_source::none;
}

// T-stage distance to availability in the documented unstalled examples,
// not an instruction scheduler or measured hardware latency.
inline constexpr unsigned specified_vu_fmac_read_spacing = 4;
inline constexpr unsigned specified_vu_div_read_spacing = 7;
// EE-CORE v6.0 pp.73–75, 99. These are raw register bit positions,
// not generic MIPS software interrupts or a delivery scheduler.
constexpr std::uint32_t specified_pending_irq(std::uint32_t status, std::uint32_t cause)
{
    return (status & 0x00010007u) == 0x00010001u
        ? status & cause & 0x00008c00u : 0u;
}

enum class e_spec_ee_mode { kernel, supervisor, user, reserved };

constexpr e_spec_ee_mode specified_ee_mode(std::uint32_t status)
{
    if ((status & 6u) != 0)
    {
        return e_spec_ee_mode::kernel;
    }
    switch ((status >> 3u) & 3u)
    {
    case 0: return e_spec_ee_mode::kernel;
    case 1: return e_spec_ee_mode::supervisor;
    case 2: return e_spec_ee_mode::user;
    default: return e_spec_ee_mode::reserved;
    }
}

// EE-ISA v6.0 pp.314–315. Only the EIE field is affected.
constexpr std::uint32_t specified_ei_di(std::uint32_t status, bool enable)
{
    if ((status & 0x00020000u) != 0 ||
        specified_ee_mode(status) == e_spec_ee_mode::kernel)
    {
        status = enable ? status | 0x00010000u : status & ~0x00010000u;
    }
    return status;
}

enum class e_spec_exception_vector { refill, common, interrupt, reset_nmi, counter, debug };

// EE-CORE v6.0 p.90, Table 4-1. Selection after recognition, not
// arbitration. Refill is distinct from an invalid matching TLB entry.
constexpr std::uint32_t specified_exception_vector(e_spec_exception_vector kind,
    std::uint32_t status)
{
    const bool bev = (status & 0x00400000u) != 0;
    const bool dev = (status & 0x00800000u) != 0;
    switch (kind)
    {
    case e_spec_exception_vector::reset_nmi: return 0xbfc00000u;
    case e_spec_exception_vector::counter: return dev ? 0xbfc00280u : 0x80000080u;
    case e_spec_exception_vector::debug: return dev ? 0xbfc00300u : 0x80000100u;
    case e_spec_exception_vector::interrupt: return bev ? 0xbfc00400u : 0x80000200u;
    case e_spec_exception_vector::refill:
        if ((status & 2u) == 0)
        {
            return bev ? 0xbfc00200u : 0x80000000u;
        }
        [[fallthrough]];
    case e_spec_exception_vector::common: return bev ? 0xbfc00380u : 0x80000180u;
    }
    return 0u;
}

struct s_spec_exception_restart
{
    std::uint32_t address;
    bool delay;
};

// EE-CORE v6.0 pp.90–91, 101. Only EPC/BD; caller supplies the
// cancelled instruction address, not the next dispatch address.
constexpr s_spec_exception_restart specified_level1_restart(std::uint32_t status,
    std::uint32_t pc, bool delay, std::uint32_t epc, bool bd)
{
    return (status & 2u) != 0 ? s_spec_exception_restart{epc, bd} :
        s_spec_exception_restart{delay ? pc - 4u : pc, delay};
}

struct s_spec_eret
{
    std::uint32_t pc;
    std::uint32_t status;
};

// EE-ISA v6.0 p.316: assumes an executable ERET, not in a delay slot.
// Only the architectural PC and Status changes, not pipeline flushing.
constexpr s_spec_eret specified_eret(std::uint32_t status, std::uint32_t epc,
    std::uint32_t error_epc)
{
    return (status & 4u) != 0 ? s_spec_eret{error_epc, status & ~4u} :
        s_spec_eret{epc, status & ~2u};
}
// EE-CORE v6.0 pp.156,158–159. Use raw bits rather than host float.
constexpr bool specified_fpu_zero(std::uint32_t bits)
{
    return (bits & 0x7f800000u) == 0;
}

constexpr std::uint32_t specified_fcr0(std::uint8_t revision)
{
    return 0x2e00u | revision;
}

constexpr std::uint32_t specified_fcr31_readback(std::uint32_t flags)
{
    return (flags & 0x0083c078u) | 0x01000001u;
}

// Caller supplies only the cause bits affected by an instruction,
// and the subset newly raised. Unaffected causes and sticky flags survive.
constexpr std::uint32_t specified_fpu_flags(std::uint32_t previous,
    std::uint32_t affected, std::uint32_t raised)
{
    affected &= 0x0003c000u;
    raised &= affected;
    return specified_fcr31_readback((previous & ~affected) | raised | (raised >> 11u));
}

// EE-ISA v6.0 p.356: CVT.W.S truncates toward zero and saturates.
// Return the two's-complement word as raw unsigned bits.
constexpr std::uint32_t specified_cvt_w_s(std::uint32_t bits)
{
    const auto exponent = (bits >> 23u) & 255u;
    const bool negative = (bits >> 31u) != 0;
    if (exponent < 127u)
    {
        return 0u;
    }
    if (exponent > 157u)
    {
        return negative ? 0x80000000u : 0x7fffffffu;
    }
    const auto significand = (bits & 0x007fffffu) | 0x00800000u;
    const auto magnitude = exponent >= 150u ? significand << (exponent - 150u) :
        significand >> (150u - exponent);
    return negative ? 0u - magnitude : magnitude;
}

struct s_spec_div_zero
{
    std::uint32_t bits;
    std::uint32_t fcr31;
};

// EE-CORE v6.0 pp.156,163; EE-ISA p.357. Only zero-divisor cases,
// with I/D cause and sticky updates; normal division is not modeled.
constexpr std::optional<s_spec_div_zero> specified_div_zero(std::uint32_t fs,
    std::uint32_t ft, std::uint32_t previous_flags)
{
    if (!specified_fpu_zero(ft))
    {
        return {};
    }
    const auto bits = 0x7fffffffu | ((fs ^ ft) & 0x80000000u);
    const auto raised = specified_fpu_zero(fs) ? 0x00020000u : 0x00010000u;
    return s_spec_div_zero{bits, specified_fpu_flags(previous_flags, 0x00030000u, raised)};
}
// EE-CORE v6.0 pp.66,71,100–103. An already classified fault,
// not a TLB search, alignment check or privilege decision.
enum class e_spec_address_fault { refill, invalid, modified, address_error };

struct s_spec_address_fault
{
    unsigned exception_code;
    e_spec_exception_vector vector;
    std::uint32_t bad_vaddr;
    // Empty fields are undefined in this fault class, not preserved.
    std::optional<std::uint32_t> context;
    std::optional<std::uint32_t> entry_hi;
};

constexpr std::optional<s_spec_address_fault> specified_address_fault(
    e_spec_address_fault kind, bool store, std::uint32_t address,
    std::uint32_t prior_context, std::uint8_t asid)
{
    unsigned code = 0;
    switch (kind)
    {
    case e_spec_address_fault::refill:
    case e_spec_address_fault::invalid:
        code = store ? 3u : 2u;
        break;
    case e_spec_address_fault::modified:
        if (!store)
        {
            return {};
        }
        code = 1u;
        break;
    case e_spec_address_fault::address_error:
        return s_spec_address_fault{store ? 5u : 4u,
            e_spec_exception_vector::common, address, {}, {}};
    default:
        return {};
    }
    return s_spec_address_fault{code,
        kind == e_spec_address_fault::refill ? e_spec_exception_vector::refill :
            e_spec_exception_vector::common,
        address, (prior_context & 0xff800000u) | ((address >> 9u) & 0x007ffff0u),
        (address & 0xffffe000u) | asid};
}

// EE-CORE v6.0 pp.75,96. Input is an NMI edge at the cancelled
// instruction; recognition is suppressed by ERL, irrespective of IE/EXL.
struct s_spec_nmi
{
    std::uint32_t pc, status, cause, error_epc;
};

constexpr std::optional<s_spec_nmi> specified_nmi(std::uint32_t status,
    std::uint32_t cause, std::uint32_t pc, bool delay)
{
    if ((status & 4u) != 0)
    {
        return {};
    }
    return s_spec_nmi{0xbfc00000u, status | 0x00400004u,
        (cause & ~0x40070000u) | 0x00010000u | (delay ? 0x40000000u : 0u),
        delay ? pc - 4u : pc};
}
// EE-ISA v6.0 pp.349–352; EE-CORE p.156.
// Map the finite EE format to an ordered unsigned key. Exponent-zero
// inputs, including both zero signs, share one key.
constexpr std::uint32_t specified_fpu_order_key(std::uint32_t bits)
{
    if (specified_fpu_zero(bits))
    {
        bits = 0;
    }
    return (bits & 0x80000000u) != 0 ? ~bits : bits ^ 0x80000000u;
}

enum class e_spec_fpu_compare { always_false, equal, less, less_equal };

// Returns FCR31 readback after an already executable comparison.
// No arithmetic cause/sticky flags are modified.
constexpr std::optional<std::uint32_t> specified_fpu_compare(e_spec_fpu_compare op,
    std::uint32_t fs, std::uint32_t ft, std::uint32_t prior)
{
    const auto a = specified_fpu_order_key(fs);
    const auto b = specified_fpu_order_key(ft);
    bool condition = false;
    switch (op)
    {
    case e_spec_fpu_compare::always_false: break;
    case e_spec_fpu_compare::equal: condition = a == b; break;
    case e_spec_fpu_compare::less: condition = a < b; break;
    case e_spec_fpu_compare::less_equal: condition = a <= b; break;
    default: return {};
    }
    return specified_fcr31_readback((prior & ~0x00800000u) |
        (condition ? 0x00800000u : 0u));
}
// EE-VU v6.0 pp.46–47,195. T-stage to F-stage spacing;
// the next FDIV and WAITQ interlock, a Q consumer alone does not.
constexpr std::optional<unsigned> specified_vu_fdiv_spacing(const s_instruction& instruction)
{
    if (instruction.domain != e_domain::vu_lower)
    {
        return {};
    }
    if (instruction.name == "div" || instruction.name == "sqrt")
    {
        return 7u;
    }
    if (instruction.name == "rsqrt")
    {
        return 13u;
    }
    return {};
}

constexpr unsigned specified_vu_q_stall(const s_instruction& instruction, unsigned remaining)
{
    return instruction.domain == e_domain::vu_lower &&
        (instruction.name == "waitq" || specified_vu_fdiv_spacing(instruction).has_value())
        ? remaining : 0u;
}

// EE-VU v6.0 p.50. This is a placement requirement for a known
// conditional-branch operand producer, not an automatic stall rule.
constexpr unsigned specified_vu_branch_operand_gap(const s_instruction& producer)
{
    const auto name = producer.name;
    return producer.domain == e_domain::vu_lower &&
        (name == "fcand" || name == "fceq" || name == "fcget" || name == "fcor" ||
         name == "fmand" || name == "fmeq" || name == "fmor" ||
         name == "fsand" || name == "fseq" || name == "fsor") ? 0u : 1u;
}
// EE-VU v6.0 p.211, section 5.4.2. Only ordinary VF/VI registers;
// control registers and special-register transfer timing are separate.
enum class e_spec_vu_reg_bank { vf, vi };

constexpr bool specified_vu_macro_register_hazard(e_spec_vu_reg_bank pending_bank,
    unsigned pending_reg, e_spec_vu_reg_bank next_bank, unsigned next_reg)
{
    const auto valid = [](e_spec_vu_reg_bank bank, unsigned reg)
    {
        return reg != 0 && ((bank == e_spec_vu_reg_bank::vf && reg < 32) ||
            (bank == e_spec_vu_reg_bank::vi && reg < 16));
    };
    return valid(pending_bank, pending_reg) && valid(next_bank, next_reg) &&
        pending_reg == next_reg;
}

// The pending operand is a prior outstanding write; next operand is
// either a read (RAW) or a write (WAW). Lanes do not enter this predicate.

// EE-VU v6.0 pp.210,218. Caller supplies time until Q writeback;
// no automatic synchronization for ordinary Q consumers.
constexpr std::optional<unsigned> specified_vu_macro_q_stall(
    const s_instruction& instruction, unsigned remaining)
{
    if (instruction.domain != e_domain::cop2_macro)
    {
        return {};
    }
    const auto name = instruction.name;
    return name == "vwaitq" || name == "vdiv" || name == "vsqrt" ||
        name == "vrsqrt" ? remaining : 0u;
}

constexpr bool specified_vu_efu_operation(const s_instruction& instruction)
{
    if (instruction.domain != e_domain::vu_lower)
    {
        return false;
    }
    const auto name = instruction.name;
    return name == "esadd" || name == "ersadd" || name == "eleng" ||
        name == "erleng" || name == "eatanxy" || name == "eatanxz" ||
        name == "esum" || name == "ercpr" || name == "esqrt" ||
        name == "ersqrt" || name == "esin" || name == "eatan" || name == "eexp";
}

// EE-VU v6.0 pp.48–49,194. Remaining is the distance from the
// candidate T stage to pending P writeback. EFU and WAITP can issue
// in the final execution stage; the following pair can read P.
// MFP does not interlock. Empty means outside this scoped VU1 query.
constexpr std::optional<unsigned> specified_vu_p_stall(
    const s_instruction& instruction, e_vu_unit unit, unsigned remaining)
{
    if (unit != e_vu_unit::vu1 || instruction.domain != e_domain::vu_lower)
    {
        return {};
    }
    if (instruction.name == "mfp")
    {
        return 0u;
    }
    if (instruction.name == "waitp" || specified_vu_efu_operation(instruction))
    {
        return remaining > 0 ? remaining - 1u : 0u;
    }
    return {};
}

// EE-VU v6.0 pp.216–218, section 5.4.6. Only interlock against
// an ongoing VU0 micro subroutine, not other pipeline/cache hazards.
// M-release is the caller's established transfer-permission state,
// not a sample of an arbitrary fetched microinstruction.
enum class e_spec_vu_transfer_gate { available, wait_completion, wait_m_release };

constexpr e_spec_vu_transfer_gate specified_vu0_transfer_gate(bool to_vu,
    bool interlocked, bool micro_active, bool m_release)
{
    if (!interlocked || !micro_active)
    {
        return e_spec_vu_transfer_gate::available;
    }
    if (!to_vu)
    {
        return e_spec_vu_transfer_gate::wait_completion;
    }
    return m_release ? e_spec_vu_transfer_gate::available :
        e_spec_vu_transfer_gate::wait_m_release;
}
// EE-VU v6.0 pp.201–204, section 5.1.3. Control indices 16–31;
// ordinary VI transfers, pipeline hazards and instruction legality are separate.
enum class e_spec_vu_control_access { outside, available, timing_sensitive, ignored };

constexpr e_spec_vu_control_access specified_vu_control_access(unsigned index,
    bool write, bool vu0_running, bool vu1_running)
{
    using a = e_spec_vu_control_access;
    switch (index)
    {
    case 16:
    case 18:
        return vu0_running ? a::timing_sensitive : a::available;
    case 17:
        return write ? a::outside : vu0_running ? a::timing_sensitive : a::available;
    case 20:
    case 21:
    case 22:
        return vu0_running ? a::outside : a::available;
    case 26:
        return write || vu0_running ? a::outside : a::available;
    case 27:
    case 28:
        return a::available;
    case 29:
        return write ? a::outside : a::available;
    case 31:
        return !write ? a::outside : vu1_running ? a::ignored : a::available;
    default:
        return a::outside;
    }
}

// Mask of meaningful CCR readback bits, not a write mask.
constexpr std::optional<std::uint32_t> specified_vu_control_read_mask(unsigned index)
{
    switch (index)
    {
    case 16: return 0xfffu;
    case 17: case 26: case 27: return 0xffffu;
    case 18: return 0xffffffu;
    case 20: return 0x7fffffu;
    case 21: case 22: return 0xffffffffu;
    case 28: return 0x0c0cu;
    case 29: return 0x7fafu;
    default: return {};
    }
}

constexpr std::uint32_t specified_vu_status_write(std::uint32_t prior, std::uint32_t value)
{
    return (prior & 0x3fu) | (value & 0xfc0u);
}

struct s_spec_vu_fbrst
{
    bool force_break0, reset0, force_break1, reset1;
    std::uint32_t enable_readback;
};

constexpr s_spec_vu_fbrst specified_vu_fbrst(std::uint32_t value)
{
    return {(value & 1u) != 0, (value & 2u) != 0,
        (value & 0x100u) != 0, (value & 0x200u) != 0, value & 0x0c0cu};
}

// EE-VU v6 pp.63–64,203,363. The enable bits gate the
// debug stop itself as well as its interrupt request. Do not infer
// simultaneous D/T stop priority or global interrupt delivery.
struct s_vu_debug_gate
{
    bool d, t;
};

constexpr s_vu_debug_gate specified_vu_debug_gate(e_vu_unit unit,
    std::uint32_t upper, std::uint32_t fbrst)
{
    const auto control = specified_vu_pair_control(upper);
    const auto shift = unit == e_vu_unit::vu1 ? 8u : 0u;
    return {control.debug_break && (fbrst & (4u << shift)) != 0,
        control.debug_halt && (fbrst & (8u << shift)) != 0};
}


// CMSAR0 uses pair units (VCALLMSR, p.250); CMSAR1 uses byte units
// (p.204). Only well-aligned in-range launch addresses are projected.
// No wrapping or launch scheduling is inferred.
constexpr std::optional<std::uint32_t> specified_vu_cmsar_address(e_vu_unit unit,
    std::uint32_t value)
{
    if (unit == e_vu_unit::vu0 && value < 512u)
    {
        return value * 8u;
    }
    if (unit == e_vu_unit::vu1 && value < 16384u && value % 8u == 0)
    {
        return value;
    }
    return {};
}
// EE-CORE v6.0 pp.114–117. Classify only the privilege and segment
// stage of translation. Alignment and instruction-specific access are
// separate; kseg0 cache policy is supplied by Config.K0.
enum class e_spec_segment { mapped, direct_config, direct_uncached, address_error, unspecified };

struct s_spec_segment
{
    e_spec_segment kind;
    std::optional<std::uint32_t> physical;
};

constexpr s_spec_segment specified_ee_segment(std::uint32_t status, std::uint32_t address)
{
    using s = e_spec_segment;
    const auto mode = specified_ee_mode(status);
    const auto region = address >> 29u;
    if (mode == e_spec_ee_mode::reserved)
    {
        return {s::unspecified, {}};
    }
    if (mode == e_spec_ee_mode::user)
    {
        return {region < 4u ? s::mapped : s::address_error, {}};
    }
    if (mode == e_spec_ee_mode::supervisor)
    {
        return {region < 4u || region == 6u ? s::mapped : s::address_error, {}};
    }
    if (region < 4u && (status & 4u) != 0)
    {
        return {s::direct_uncached, address};
    }
    if (region == 4u || region == 5u)
    {
        return {region == 4u ? s::direct_config : s::direct_uncached,
            address & 0x1fffffffu};
    }
    return {s::mapped, {}};
}

// EE-CORE v6.0 pp.65,67,119–124. Caller supplies a complete list
// of ordinary entries to inspect, in COP0 register representation.
// Scratchpad entries and unsupported masks prevent a definitive result.
struct s_spec_tlb_entry
{
    std::uint32_t entry_hi, entry_lo0, entry_lo1, mask;
};

enum class e_spec_tlb_result { translated, refill, invalid, modified, multiple, unspecified };

struct s_spec_tlb_lookup
{
    e_spec_tlb_result kind;
    std::optional<std::size_t> entry;
    std::optional<std::uint32_t> physical;
    std::optional<unsigned> cache_mode;
};

constexpr s_spec_tlb_lookup specified_ordinary_tlb_lookup(
    std::span<const s_spec_tlb_entry> entries, std::uint32_t address,
    std::uint8_t asid, bool store)
{
    using r = e_spec_tlb_result;
    if (entries.size() > 48u)
    {
        return {r::unspecified, {}, {}, {}};
    }
    std::optional<std::size_t> matched;
    for (std::size_t i = 0; i < entries.size(); ++i)
    {
        const auto& entry = entries[i];
        const auto page = specified_tlb_page_bytes(entry.mask);
        if (page == 0 || (entry.entry_lo0 & 0x80000000u) != 0)
        {
            return {r::unspecified, {}, {}, {}};
        }
        const auto pair_mask = ~(page * 2u - 1u);
        const bool vpn_matches = (entry.entry_hi & pair_mask) == (address & pair_mask);
        const bool asid_matches = specified_tlb_global(entry.entry_lo0, entry.entry_lo1) ||
            (entry.entry_hi & 255u) == asid;
        if (vpn_matches && asid_matches)
        {
            if (matched)
            {
                return {r::multiple, {}, {}, {}};
            }
            matched = i;
        }
    }
    if (!matched)
    {
        return {r::refill, {}, {}, {}};
    }
    const auto& entry = entries[*matched];
    const auto page = specified_tlb_page_bytes(entry.mask);
    const auto lo = (address & page) != 0 ? entry.entry_lo1 : entry.entry_lo0;
    if ((lo & 2u) == 0)
    {
        return {r::invalid, matched, {}, {}};
    }
    if (store && (lo & 4u) == 0)
    {
        return {r::modified, matched, {}, {}};
    }
    const auto cache = (lo >> 3u) & 7u;
    if (specified_tlb_cache_mode(cache) != e_spec_constraint::matches)
    {
        return {r::unspecified, matched, {}, {}};
    }
    const auto base = ((lo & 0x03ffffc0u) << 6u) & ~(page - 1u);
    return {r::translated, matched, base | (address & (page - 1u)), cache};
}

// EE-CORE v6.0 pp.65,125,140. A selected SPRAM entry only, not a
// mixed associative search. No main-memory physical address is inferred.
enum class e_spec_spram_result { translated, miss, invalid, modified, unspecified };

struct s_spec_spram_lookup
{
    e_spec_spram_result kind;
    std::optional<unsigned> offset;
};

constexpr s_spec_spram_lookup specified_spram_lookup(
    const s_spec_tlb_entry& entry, std::uint32_t address, std::uint8_t asid, bool store)
{
    using r = e_spec_spram_result;
    const auto base = entry.entry_hi & 0xffffe000u;
    if (specified_spram_mapping(base, entry.mask, entry.entry_lo0, entry.entry_lo1) !=
        e_spec_constraint::matches)
    {
        return {r::unspecified, {}};
    }
    if ((address & 0xffffc000u) != base ||
        (!specified_tlb_global(entry.entry_lo0, entry.entry_lo1) &&
         (entry.entry_hi & 255u) != asid))
    {
        return {r::miss, {}};
    }
    if ((entry.entry_lo0 & 2u) == 0)
    {
        return {r::invalid, {}};
    }
    if (store && (entry.entry_lo0 & 4u) == 0)
    {
        return {r::modified, {}};
    }
    return {r::translated, address & 0x3fffu};
}

// EE-CORE v6.0 pp.64,68. Advance by caller-supplied instruction
// execution cycles, not retired instructions or arbitrary elapsed time.
constexpr std::optional<unsigned> specified_tlb_random_advance(
    unsigned wired, unsigned random, std::uint64_t execution_cycles)
{
    if (wired > 47u || random < wired || random > 47u)
    {
        return {};
    }
    const auto count = 48u - wired;
    const auto steps = static_cast<unsigned>(execution_cycles % count);
    return wired + (random - wired + count - steps) % count;
}

constexpr std::optional<unsigned> specified_tlb_random_after_wired_write(unsigned wired)
{
    return wired <= 47u ? std::optional<unsigned>{47u} : std::nullopt;
}

// Complete bounded address-routing query: no memory access or exception
// delivery. Caller supplies the active TLB entries and Config.K0.
enum class e_spec_translation
{
    main_memory, scratchpad, address_error, refill, invalid, modified,
    multiple, unspecified
};

struct s_spec_translation
{
    e_spec_translation kind;
    std::optional<std::size_t> entry;
    std::optional<std::uint32_t> physical;
    std::optional<unsigned> scratch_offset;
    std::optional<unsigned> cache_mode;
};

struct s_spec_tlb_region
{
    std::uint32_t base;
    unsigned bytes;
    bool scratchpad;
};

constexpr std::optional<s_spec_tlb_region> specified_tlb_region(const s_spec_tlb_entry& entry)
{
    if ((entry.entry_lo0 & 0x80000000u) != 0)
    {
        const auto base = entry.entry_hi & 0xffffe000u;
        if (specified_spram_mapping(base, entry.mask, entry.entry_lo0, entry.entry_lo1) !=
            e_spec_constraint::matches)
        {
            return {};
        }
        return s_spec_tlb_region{base, 16384u, true};
    }
    const auto page = specified_tlb_page_bytes(entry.mask);
    if (page == 0)
    {
        return {};
    }
    return s_spec_tlb_region{entry.entry_hi & ~(page * 2u - 1u), page * 2u, false};
}

// Check matching coverage independent of V/D and cache policy. Invalid
// entries still participate in matching. Unsupported configurations
// are not silently ignored.
constexpr s_spec_translation specified_ee_translate(std::uint32_t status, unsigned k0,
    std::span<const s_spec_tlb_entry> entries, std::uint32_t address,
    std::uint8_t asid, bool store)
{
    using r = e_spec_translation;
    const auto segment = specified_ee_segment(status, address);
    if (segment.kind == e_spec_segment::address_error)
    {
        return {r::address_error, {}, {}, {}, {}};
    }
    if (segment.physical)
    {
        const unsigned cache = segment.kind == e_spec_segment::direct_uncached ? 2u : k0;
        if (cache != 0u && specified_tlb_cache_mode(cache) != e_spec_constraint::matches)
        {
            return {r::unspecified, {}, {}, {}, {}};
        }
        return {r::main_memory, {}, segment.physical, {}, cache};
    }
    if (segment.kind != e_spec_segment::mapped || entries.size() > 48u)
    {
        return {r::unspecified, {}, {}, {}, {}};
    }
    std::optional<std::size_t> selected;
    bool multiple = false;
    for (std::size_t i = 0; i < entries.size(); ++i)
    {
        const auto& entry = entries[i];
        const auto region = specified_tlb_region(entry);
        if (!region)
        {
            return {r::unspecified, {}, {}, {}, {}};
        }
        if (address >= region->base && address - region->base < region->bytes &&
            (specified_tlb_global(entry.entry_lo0, entry.entry_lo1) ||
             (entry.entry_hi & 255u) == asid))
        {
            multiple = multiple || selected.has_value();
            selected = i;
        }
    }
    if (multiple)
    {
        return {r::multiple, {}, {}, {}, {}};
    }
    if (!selected)
    {
        return {r::refill, {}, {}, {}, {}};
    }
    const auto& entry = entries[*selected];
    if ((entry.entry_lo0 & 0x80000000u) != 0)
    {
        const auto result = specified_spram_lookup(entry, address, asid, store);
        const auto kind = result.kind == e_spec_spram_result::translated ? r::scratchpad :
            result.kind == e_spec_spram_result::invalid ? r::invalid :
            result.kind == e_spec_spram_result::modified ? r::modified : r::unspecified;
        return {kind, selected, {}, result.offset,
            result.offset ? std::optional<unsigned>{2u} : std::nullopt};
    }
    const auto result = specified_ordinary_tlb_lookup(std::span(&entry, 1), address, asid, store);
    const auto kind = result.kind == e_spec_tlb_result::translated ? r::main_memory :
        result.kind == e_spec_tlb_result::invalid ? r::invalid :
        result.kind == e_spec_tlb_result::modified ? r::modified : r::unspecified;
    return {kind, selected, result.physical, {}, result.cache_mode};
}

// Classify table-wide overlapping virtual match domains, including
// the neighbouring 16 KiB page-pair restriction in section 5.2.5.
// Distinct non-global ASIDs do not intersect in the lookup domain.
enum class e_spec_tlb_table_status { supported, overlapping, unspecified };

constexpr e_spec_tlb_table_status specified_tlb_table_status(std::span<const s_spec_tlb_entry> entries)
{
    using s = e_spec_tlb_table_status;
    if (entries.size() > 48u)
    {
        return s::unspecified;
    }
    for (const auto& entry : entries)
    {
        if (!specified_tlb_region(entry))
        {
            return s::unspecified;
        }
    }
    for (std::size_t i = 0; i < entries.size(); ++i)
    {
        const auto a = *specified_tlb_region(entries[i]);
        for (std::size_t j = i + 1; j < entries.size(); ++j)
        {
            const auto b = *specified_tlb_region(entries[j]);
            if (!specified_tlb_global(entries[i].entry_lo0, entries[i].entry_lo1) &&
                !specified_tlb_global(entries[j].entry_lo0, entries[j].entry_lo1) &&
                (entries[i].entry_hi & 255u) != (entries[j].entry_hi & 255u))
            {
                continue;
            }
            if (std::uint64_t{a.base} < std::uint64_t{b.base} + b.bytes &&
                std::uint64_t{b.base} < std::uint64_t{a.base} + a.bytes)
            {
                return s::overlapping;
            }
        }
    }
    return s::supported;
}

// Map recognized translation faults to the existing level-1 register
// projection. Multiple/undefined and successful results are not faults.
constexpr std::optional<s_spec_address_fault> specified_translation_fault(
    const s_spec_translation& translation, bool store, std::uint32_t address,
    std::uint32_t prior_context, std::uint8_t asid)
{
    switch (translation.kind)
    {
    case e_spec_translation::address_error:
        return specified_address_fault(e_spec_address_fault::address_error, store, address, prior_context, asid);
    case e_spec_translation::refill:
        return specified_address_fault(e_spec_address_fault::refill, store, address, prior_context, asid);
    case e_spec_translation::invalid:
        return specified_address_fault(e_spec_address_fault::invalid, store, address, prior_context, asid);
    case e_spec_translation::modified:
        return specified_address_fault(e_spec_address_fault::modified, store, address, prior_context, asid);
    default:
        return {};
    }
}

// EE-CORE pp.90–92,95–98. Inputs denote recognized events and the
// cancelled PC, not an instruction classifier or pipeline scheduler.
struct s_spec_exception_state
{
    std::uint32_t pc, status, cause, epc, error_epc;
};

constexpr std::optional<s_spec_exception_state> specified_level1_entry(
    s_spec_exception_state previous, unsigned code, e_spec_exception_vector vector,
    bool delay, std::optional<unsigned> coprocessor = {})
{
    const bool supported = code == 0 || (code >= 1 && code <= 7) ||
        (code >= 8 && code <= 13);
    if (!supported || (vector != e_spec_exception_vector::refill &&
        vector != e_spec_exception_vector::interrupt && vector != e_spec_exception_vector::common) ||
        (vector == e_spec_exception_vector::refill && code != 2 && code != 3) ||
        ((code == 0) != (vector == e_spec_exception_vector::interrupt)) ||
        ((code == 11) != coprocessor.has_value()) ||
        (coprocessor && *coprocessor > 3u))
    {
        return {};
    }
    // External IRQ and bus error cannot be recognized during ERL.
    if ((previous.status & 4u) != 0 && (code == 0 || code == 6 || code == 7))
    {
        return {};
    }
    if (code == 0 && specified_pending_irq(previous.status, previous.cause) == 0)
    {
        return {};
    }
    const auto restart = specified_level1_restart(previous.status, previous.pc,
        delay, previous.epc, (previous.cause & 0x80000000u) != 0);
    previous.pc = specified_exception_vector(vector, previous.status);
    previous.status |= 2u;
    previous.epc = restart.address;
    previous.cause = (previous.cause & ~0x8000007cu) | (code << 2u) |
        (restart.delay ? 0x80000000u : 0u);
    if (coprocessor)
    {
        previous.cause = (previous.cause & ~0x30000000u) | (*coprocessor << 28u);
    }
    return previous;
}

enum class e_spec_level2_event { nmi, counter, debug };

constexpr std::optional<s_spec_exception_state> specified_level2_entry(
    s_spec_exception_state previous, e_spec_level2_event event, bool delay)
{
    if ((previous.status & 4u) != 0)
    {
        return {};
    }
    unsigned code = 0;
    auto vector = e_spec_exception_vector::reset_nmi;
    switch (event)
    {
    case e_spec_level2_event::nmi:
        code = 1;
        previous.status |= 0x00400000u;
        break;
    case e_spec_level2_event::counter:
        code = 2;
        vector = e_spec_exception_vector::counter;
        break;
    case e_spec_level2_event::debug:
        code = 3;
        vector = e_spec_exception_vector::debug;
        break;
    default: return {};
    }
    previous.error_epc = delay ? previous.pc - 4u : previous.pc;
    previous.pc = specified_exception_vector(vector, previous.status);
    previous.status |= 4u;
    previous.cause = (previous.cause & ~0x40070000u) | (code << 16u) |
        (delay ? 0x40000000u : 0u);
    return previous;
}

// Only reset effects explicitly listed in section 4.2.1; the mask
// identifies known fields, not all reserved-zero bits in each register.
struct s_spec_known_bits
{
    std::uint32_t mask, value;
};

struct s_spec_reset_projection
{
    std::uint32_t pc;
    s_spec_known_bits status, cause, config, pccr, bpc;
    unsigned random, wired;
};

inline constexpr s_spec_reset_projection specified_reset{
    0xbfc00000u, {0x00401004u, 0x00400004u}, {0x00070000u, 0u},
    {0x00073000u, 0u}, {0x80000000u, 0u}, {0xe0000000u, 0u}, 47u, 0u};

// EE-CORE pp.144–151. Event numbers are relative to the selected
// counter; caller supplies the events rather than deriving pipeline timing.
constexpr std::optional<bool> specified_pcr_event_enabled(unsigned counter,
    std::uint32_t pccr, std::uint32_t status, unsigned event)
{
    if (counter > 1u || event > 16u || (counter == 0 && event == 0))
    {
        return {};
    }
    const unsigned shift = counter * 10u;
    const unsigned selected = (pccr >> (shift + 5u)) & 31u;
    if (selected > 16u || (counter == 0 && selected == 0))
    {
        return {};
    }
    if (selected == 16u || event == 16u || selected != event ||
        (pccr & 0x80000000u) == 0 || (status & 4u) != 0)
    {
        return false;
    }
    const auto mode = specified_ee_mode(status);
    if (mode == e_spec_ee_mode::reserved)
    {
        return {};
    }
    const unsigned bit = (status & 2u) != 0 ? 1u :
        mode == e_spec_ee_mode::kernel ? 2u :
        mode == e_spec_ee_mode::supervisor ? 3u : 4u;
    return (pccr & (1u << (shift + bit))) != 0;
}

constexpr bool specified_pcr_exception_pending(std::uint32_t pccr,
    std::uint32_t status, std::uint32_t pcr0, std::uint32_t pcr1)
{
    return (status & 4u) == 0 && (pccr & 0x80000000u) != 0 &&
        ((pcr0 | pcr1) & 0x80000000u) != 0;
}

// One event, only until first overflow. After OVFL is already set,
// leave further progression unspecified rather than inventing behavior.
constexpr std::optional<std::uint32_t> specified_pcr_step(unsigned counter,
    std::uint32_t pccr, std::uint32_t status, unsigned event, std::uint32_t previous)
{
    const auto enabled = specified_pcr_event_enabled(counter, pccr, status, event);
    if (!enabled || (*enabled && (previous & 0x80000000u) != 0))
    {
        return {};
    }
    return *enabled ? previous + 1u : previous;
}
}
