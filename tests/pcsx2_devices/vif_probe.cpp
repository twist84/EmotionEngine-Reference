#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>

using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using uint = unsigned int;

enum GIF_TRANSFER_TYPE { GIF_TRANS_DIRECT, GIF_TRANS_DIRECTHL };
constexpr unsigned VIF_TIMING_BREAK = 1; // Named fixture value, not upstream ordinal.
struct s_vif
{
    struct s_tag { uint size; } tag;
    uint vifpacketsize, cmd, pass;
    struct s_stall { bool enabled; unsigned value; } vifstalled;
};
static s_vif vif1{};
struct s_regs
{
    u32 code;
    struct s_stat { bool VGW; } stat;
};
static s_regs vif1Regs{};
static int vif1ch;
static bool stall_enable;
static bool VifStallEnable(int channel)
{
    return channel == vif1ch && stall_enable;
}

static unsigned warning_count, stall_warning_count;
struct s_log
{
    template <typename... t_args>
    void Warning(const char*, t_args...)
    {
        ++warning_count;
    }
};
static s_log DevCon;
#define GUNIT_WARN(...) do { ++stall_warning_count; } while (false)

struct s_gif
{
    uint accepted, requested, calls;
    GIF_TRANSFER_TYPE type;
    const u8* pointer;
    uint TransferGSPacketData(GIF_TRANSFER_TYPE transfer, u8* data, uint size)
    {
        ++calls;
        requested = size;
        type = transfer;
        pointer = data;
        return accepted;
    }
};
static s_gif gifUnit{};
template <int idx>
int vifCode_Null(int, u32*)
{
    return -1;
}
#define __fi inline
#include "vif.inc"
#undef __fi

int main()
{
    unsigned initialization = 0, transfers = 0, partial_progress = 0, errors = 0;
    std::array<u32, 16> data{};
    const auto* bytes = reinterpret_cast<const u8*>(data.data());
    for (unsigned hl = 0; hl < 2; ++hl)
    {
        const u32 command = hl ? 0x51000000u : 0x50000000u;
        for (unsigned imm : {0u, 1u, 2u, 32768u, 65535u})
        {
            vif1 = {{9}, 7, command, 0, {false, 0}};
            vif1Regs = {command | imm, {true}};
            gifUnit = {};
            const int ret = _vifCode_Direct<1>(0, bytes, hl != 0);
            const unsigned expected = (imm == 0 ? 65536u : imm) * 4u;
            errors += ret != 1 || vif1.tag.size != expected || vif1.pass != 1 ||
                vif1.cmd != command || gifUnit.calls != 0 || !vif1Regs.stat.VGW;
            std::cout << "I " << hl << ' ' << imm << ' ' << ret << ' '
                      << vif1.tag.size << ' ' << vif1.pass << ' ' << vif1.cmd
                      << ' ' << gifUnit.calls << ' ' << vif1Regs.stat.VGW << '\n';
            ++initialization;
        }
        for (unsigned remaining : {1u, 4u, 5u, 16u, 262144u})
        {
            for (unsigned available : {0u, 1u, 4u, 8u, 16u})
            {
                const unsigned requested = std::min(remaining, available);
                for (unsigned accepted = 0; accepted <= requested; ++accepted)
                {
                    for (unsigned gate = 0; gate < 2; ++gate)
                    {
                        vif1 = {{remaining}, available, command, 1, {false, 0}};
                        vif1Regs = {command, {true}};
                        gifUnit = {accepted * 4, 0, 0, GIF_TRANS_DIRECT, nullptr};
                        stall_enable = gate != 0;
                        warning_count = stall_warning_count = 0;
                        const int ret = _vifCode_Direct<1>(1, bytes, hl != 0);
                        const bool stalled = accepted != requested;
                        const bool retired = !stalled && accepted == remaining;
                        const bool break_set = stalled || retired;
                        errors += vif1.tag.size != remaining - accepted ||
                            ret != (stalled ? 0 : static_cast<int>(accepted)) ||
                            vif1.pass != (retired ? 0u : 1u) ||
                            vif1.cmd != (retired ? 0u : command) ||
                            vif1Regs.stat.VGW != stalled ||
                            vif1.vifstalled.enabled != (break_set && gate != 0) ||
                            vif1.vifstalled.value != (break_set ? VIF_TIMING_BREAK : 0u) ||
                            gifUnit.requested != requested * 4 ||
                            gifUnit.calls != 1 || gifUnit.pointer != bytes ||
                            gifUnit.type != (hl ? GIF_TRANS_DIRECTHL : GIF_TRANS_DIRECT) ||
                            warning_count != unsigned(requested == 0) ||
                            stall_warning_count != unsigned(stalled);
                        partial_progress += stalled && accepted != 0;
                        std::cout << "T " << hl << ' ' << remaining << ' ' << available
                                  << ' ' << accepted << ' ' << gate << ' ' << ret << ' '
                                  << vif1.tag.size << ' ' << vif1.pass << ' ' << vif1.cmd
                                  << ' ' << vif1Regs.stat.VGW << ' ' << vif1.vifstalled.enabled
                                  << ' ' << vif1.vifstalled.value << ' ' << gifUnit.requested
                                  << ' ' << gifUnit.calls << ' ' << unsigned(gifUnit.type)
                                  << ' ' << warning_count << ' ' << stall_warning_count << '\n';
                        ++transfers;
                    }
                }
            }
        }
    }
    std::cout << "S " << initialization << ' ' << transfers << ' '
              << partial_progress << ' ' << errors << '\n';
    return errors == 0 && initialization == 10 ? 0 : 1;
}
