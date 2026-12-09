#include <cstdint>
#include <iostream>
#include <cstdlib>
#include <string_view>

using u32 = std::uint32_t;
using u64 = std::uint64_t;
using u8 = std::uint8_t;
#define __ri inline
#define VUM_LOG(...) ((void)0)

#include "peer_types.inc"

// Minimal field adapter; no arithmetic, instruction dispatch, or hardware clock.
struct s_register
{
    u32 UL{};
};
struct s_pending
{
    int enable{};
    s_register reg{};
    u64 sCycle{};
    u32 Cycle{}, statusflag{};
};
struct s_fmac
{
    u32 regupper{}, reglower{}, xyzwupper{}, xyzwlower{};
    int flagreg{};
    u64 sCycle{};
    u32 Cycle{}, macflag{}, statusflag{}, clipflag{};
};
struct VURegs
{
    u32 code{};
    u64 cycle{};
    s_register VI[32]{};
    s_pending fdiv{}, efu{}, ialu[4]{};
    s_fmac fmac[4]{};
    u32 fmacreadpos{}, fmacwritepos{}, fmaccount{}, ialureadpos{}, ialucount{};
    u32 macflag{}, statusflag{}, clipflag{};
};

// The unchanged upstream NOP descriptor does not consume its VU parameter.
// Retain strict diagnostics for all original adapter code.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#include "peer_functions.inc"
#pragma GCC diagnostic pop

struct s_operation
{
    std::string_view name;
    void (*describe)(const VURegs*, _VURegsNum*);
};
constexpr s_operation operations[] =
{
    {"ADD", _vuRegsADD},
    {"ADDi", _vuRegsADDi},
    {"ADDq", _vuRegsADDq},
    {"ADDx", _vuRegsADDx},
    {"ADDy", _vuRegsADDy},
    {"ADDz", _vuRegsADDz},
    {"ADDw", _vuRegsADDw},
    {"ADDA", _vuRegsADDA},
    {"ADDAi", _vuRegsADDAi},
    {"ADDAq", _vuRegsADDAq},
    {"ADDAx", _vuRegsADDAx},
    {"ADDAy", _vuRegsADDAy},
    {"ADDAz", _vuRegsADDAz},
    {"ADDAw", _vuRegsADDAw},
    {"SUB", _vuRegsSUB},
    {"SUBi", _vuRegsSUBi},
    {"SUBq", _vuRegsSUBq},
    {"SUBx", _vuRegsSUBx},
    {"SUBy", _vuRegsSUBy},
    {"SUBz", _vuRegsSUBz},
    {"SUBw", _vuRegsSUBw},
    {"SUBA", _vuRegsSUBA},
    {"SUBAi", _vuRegsSUBAi},
    {"SUBAq", _vuRegsSUBAq},
    {"SUBAx", _vuRegsSUBAx},
    {"SUBAy", _vuRegsSUBAy},
    {"SUBAz", _vuRegsSUBAz},
    {"SUBAw", _vuRegsSUBAw},
    {"MUL", _vuRegsMUL},
    {"MULi", _vuRegsMULi},
    {"MULq", _vuRegsMULq},
    {"MULx", _vuRegsMULx},
    {"MULy", _vuRegsMULy},
    {"MULz", _vuRegsMULz},
    {"MULw", _vuRegsMULw},
    {"MULA", _vuRegsMULA},
    {"MULAi", _vuRegsMULAi},
    {"MULAq", _vuRegsMULAq},
    {"MULAx", _vuRegsMULAx},
    {"MULAy", _vuRegsMULAy},
    {"MULAz", _vuRegsMULAz},
    {"MULAw", _vuRegsMULAw},
    {"MADD", _vuRegsMADD},
    {"MADDi", _vuRegsMADDi},
    {"MADDq", _vuRegsMADDq},
    {"MADDx", _vuRegsMADDx},
    {"MADDy", _vuRegsMADDy},
    {"MADDz", _vuRegsMADDz},
    {"MADDw", _vuRegsMADDw},
    {"MADDA", _vuRegsMADDA},
    {"MADDAi", _vuRegsMADDAi},
    {"MADDAq", _vuRegsMADDAq},
    {"MADDAx", _vuRegsMADDAx},
    {"MADDAy", _vuRegsMADDAy},
    {"MADDAz", _vuRegsMADDAz},
    {"MADDAw", _vuRegsMADDAw},
    {"MSUB", _vuRegsMSUB},
    {"MSUBi", _vuRegsMSUBi},
    {"MSUBq", _vuRegsMSUBq},
    {"MSUBx", _vuRegsMSUBx},
    {"MSUBy", _vuRegsMSUBy},
    {"MSUBz", _vuRegsMSUBz},
    {"MSUBw", _vuRegsMSUBw},
    {"MSUBA", _vuRegsMSUBA},
    {"MSUBAi", _vuRegsMSUBAi},
    {"MSUBAq", _vuRegsMSUBAq},
    {"MSUBAx", _vuRegsMSUBAx},
    {"MSUBAy", _vuRegsMSUBAy},
    {"MSUBAz", _vuRegsMSUBAz},
    {"MSUBAw", _vuRegsMSUBAw},
    {"MAX", _vuRegsMAX},
    {"MAXi", _vuRegsMAXi},
    {"MAXx", _vuRegsMAXx},
    {"MAXy", _vuRegsMAXy},
    {"MAXz", _vuRegsMAXz},
    {"MAXw", _vuRegsMAXw},
    {"MINI", _vuRegsMINI},
    {"MINIi", _vuRegsMINIi},
    {"MINIx", _vuRegsMINIx},
    {"MINIy", _vuRegsMINIy},
    {"MINIz", _vuRegsMINIz},
    {"MINIw", _vuRegsMINIw},
    {"ABS", _vuRegsABS},
    {"FTOI0", _vuRegsFTOI0},
    {"FTOI4", _vuRegsFTOI4},
    {"FTOI12", _vuRegsFTOI12},
    {"FTOI15", _vuRegsFTOI15},
    {"ITOF0", _vuRegsITOF0},
    {"ITOF4", _vuRegsITOF4},
    {"ITOF12", _vuRegsITOF12},
    {"ITOF15", _vuRegsITOF15},
    {"OPMULA", _vuRegsOPMULA},
    {"OPMSUB", _vuRegsOPMSUB},
    {"CLIP", _vuRegsCLIP},
    {"NOP", _vuRegsNOP},
};

void descriptors()
{
    for (const auto& op : operations)
    {
        for (u32 mask : {0u, 1u, 5u, 15u})
        {
            for (u32 fd : {0u, 7u})
            {
                for (u32 fs : {0u, 3u})
                {
                    for (u32 ft : {0u, 5u})
                    {
                        VURegs vu{};
                        vu.code = (mask << 21) | (ft << 16) | (fs << 11) | (fd << 6);
                        _VURegsNum d{};
                        op.describe(&vu, &d);
                        std::cout << "D," << op.name << ',' << mask << ',' << fd << ',' << fs << ',' << ft
                            << ',' << +d.pipe << ',' << +d.VFwrite << ',' << +d.VFread0 << ',' << +d.VFread1
                            << ',' << +d.VFwxyzw << ',' << d.VIwrite << ',' << d.VIread << '\n';
                    }
                }
            }
        }
    }
}

void retirement()
{
    for (u32 bits = 0; bits < 16; ++bits)
    {
        for (u32 count : {1u, 2u})
        {
            for (u32 now : {3u, 4u, 5u})
            {
                for (bool forced : {false, true})
                {
                    VURegs vu{};
                    vu.VI[REG_STATUS_FLAG].UL = 0xa35;
                    vu.VI[REG_MAC_FLAG].UL = 0x1234;
                    vu.VI[REG_CLIP_FLAG].UL = 0x234567;
                    vu.fmacreadpos = 3;
                    for (u32 j = 0; j < count; ++j)
                    {
                        const u32 marker = (j == 0 ? bits : bits ^ 15u) << 16;
                        vu.cycle = j;
                        vu.fmacwritepos = (3 + j) & 3;
                        vu.statusflag = j == 0 ? 0x48a : 0x907;
                        vu.macflag = j == 0 ? 0x4567 : 0x89ab;
                        vu.clipflag = j == 0 ? 0xabcdef : 0x654321;
                        _VURegsNum upper{}, lower{};
                        upper.VIwrite = marker & ((1u << REG_MAC_FLAG) | (1u << REG_ACC_FLAG));
                        lower.VIwrite = marker & ((1u << REG_STATUS_FLAG) | (1u << REG_CLIP_FLAG));
                        _vuAddFMACStalls(&vu, &upper, true);
                        _vuAddFMACStalls(&vu, &lower, false);
                        if (static_cast<u32>(vu.fmac[vu.fmacwritepos].flagreg) != marker)
                        {
                            std::cerr << "descriptor combination failed\n";
                            std::exit(1);
                        }
                        ++vu.fmaccount; // Queue bookkeeping supplied by the fixture.
                    }
                    vu.cycle = now;
                    if (forced)
                    {
                        _vuFlushAll(&vu);
                    }
                    else
                    {
                        _vuFMACflush(&vu);
                    }
                    std::cout << "R," << bits << ',' << count << ',' << now << ',' << forced << ','
                        << vu.VI[REG_STATUS_FLAG].UL << ',' << vu.VI[REG_MAC_FLAG].UL << ','
                        << vu.VI[REG_CLIP_FLAG].UL << ',' << vu.cycle << ',' << vu.fmaccount << ','
                        << vu.fmacreadpos << '\n';
                }
            }
        }
    }
}

int main()
{
    descriptors();
    retirement();
}
