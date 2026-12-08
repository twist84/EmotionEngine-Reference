#include <ee_reference/irq_observations.hpp>
#include <ee_reference/primary_device_constraints.hpp>

#include <array>
#include <cstdint>
#include <iostream>

using u16 = std::uint16_t;
using u32 = std::uint32_t;

static u16 status_low, status_high;
static u16& psHu16(unsigned address)
{
    return address == 0xe010u ? status_low : status_high;
}

struct s_status
{
    u32 val;
    struct s_bits
    {
        bool IE, EXL, ERL, EIE;
    } b;
};

struct s_cpu
{
    struct s_cp0
    {
        struct s_named
        {
            s_status Status;
        } n;
    } CP0;
};

static s_cpu cpuRegs{};
static bool eeEventTestIsActive;
struct s_iop
{
    int iopCycleEE, iopBreak;
};
static s_iop psxRegs{};
static unsigned event_calls, event_delta;

static void cpuSetNextEventDelta(unsigned delta)
{
    ++event_calls;
    event_delta = delta;
}

#define __fi inline
#include "dmac.inc"
#undef __fi

// Original named-state adapter: enum values are fixture identifiers,
// not upstream serialized enum ordinals or bitfield layout.
enum e_path_state { GIF_PATH_IDLE, GIF_PATH_WAIT, GIF_PATH_IMAGE, GIF_PATH_OTHER };
constexpr unsigned GIF_PATH_3 = 2;
struct s_gif
{
    struct s_stat
    {
        unsigned APATH;
        bool IMT, PSE, DIR, M3R, M3P;
    } stat;
    struct s_path { e_path_state state; };
    std::array<s_path, 3> gifPath{};
    struct s_signal { bool queued; } gsSIGNAL;
#include "gif.inc"
};

int main()
{
    using namespace ee_reference::devices;
    unsigned writes = 0, pending = 0, gif = 0, reserved_differences = 0, errors = 0;
    // Every raw bit, its neighbours, all-ones and alternating masks.
    std::array<u32, 36> patterns{};
    for (unsigned i = 0; i < 32; ++i)
    {
        patterns[i] = u32{1} << i;
    }
    patterns[32] = 0;
    patterns[33] = 0xffffffffu;
    patterns[34] = 0xaaaaaaaau;
    patterns[35] = 0x55555555u;
    constexpr u32 documented = specified_dmac_status_bits | specified_dmac_mask_bits;
    for (u32 initial : patterns)
    {
        for (u32 word : patterns)
        {
            status_low = static_cast<u16>(initial);
            status_high = static_cast<u16>(initial >> 16);
            write_status(word);
            const u32 actual = u32{status_low} | (u32{status_high} << 16);
            const u32 expected = observe_dmac_status_write(initial, word);
            const u32 primary = specified_dmac_status_write(initial, word).fields;
            errors += actual != expected || (actual & documented) != primary;
            std::cout << "W " << initial << ' ' << word << ' ' << actual << ' '
                      << expected << ' ' << primary << '\n';
            ++writes;
        }
    }

    // For every raw cause bit: absent, status only, mask only, both.
    // All 32 COP0 gate combinations, both event-active states and
    // positive/nonpositive IOP budgets, with explicit callback capture.
    for (unsigned bit = 0; bit < 16; ++bit)
    {
        for (unsigned pair = 0; pair < 4; ++pair)
        {
            const u32 raw = ((pair & 1u) ? (1u << bit) : 0u) |
                            ((pair & 2u) ? (1u << (bit + 16)) : 0u);
            for (unsigned gates = 0; gates < 32; ++gates)
            {
                const u32 cp0 = ((gates & 1u) ? 1u : 0u) |
                                ((gates & 2u) ? 2u : 0u) |
                                ((gates & 4u) ? 4u : 0u) |
                                ((gates & 8u) ? 0x10000u : 0u) |
                                ((gates & 16u) ? 0x800u : 0u);
                const bool enabled = (cp0 & 0x10807u) == 0x10801u;
                for (unsigned context = 0; context < 4; ++context)
                {
                    status_low = static_cast<u16>(raw);
                    status_high = static_cast<u16>(raw >> 16);
                    cpuRegs.CP0.n.Status = {cp0, {bool(cp0 & 1u), bool(cp0 & 2u),
                                                   bool(cp0 & 4u), bool(cp0 & 0x10000u)}};
                    eeEventTestIsActive = (context & 1u) != 0;
                    const int budget = (context & 2u) ? 19 : -3;
                    psxRegs = {budget, 7};
                    event_calls = event_delta = 0;
                    cpuTestDMACInts();
                    const bool scheduled = event_calls != 0;
                    const bool primary = enabled && specified_dmac_pending(raw) != 0;
                    const bool raw_expected = enabled && (((raw & (raw >> 16)) & 0xffffu) != 0 ||
                                                          (raw & 0x8000u) != 0);
                    const bool cut = raw_expected && eeEventTestIsActive && budget > 0;
                    errors += event_calls != unsigned(raw_expected) ||
                              event_delta != (raw_expected ? 4u : 0u) ||
                              psxRegs.iopCycleEE != (cut ? 0 : budget) ||
                              psxRegs.iopBreak != (cut ? 7 + budget : 7);
                    reserved_differences += scheduled != primary;
                    std::cout << "D " << bit << ' ' << raw << ' ' << cp0 << ' '
                              << context << ' ' << event_calls << ' ' << event_delta << ' '
                              << psxRegs.iopCycleEE << ' ' << psxRegs.iopBreak << ' '
                              << primary << '\n';
                    ++pending;
                }
            }
        }
    }

    // Named path state, APATH and six independent input flags.
    for (unsigned path = 0; path < 4; ++path)
    {
        for (unsigned state = 0; state < 4; ++state)
        {
            for (unsigned flags = 0; flags < 64; ++flags)
            {
                s_gif unit{};
                unit.stat = {path, bool(flags & 1), bool(flags & 2), bool(flags & 4),
                             bool(flags & 16), bool(flags & 32)};
                unit.gsSIGNAL.queued = (flags & 8) != 0;
                unit.gifPath[GIF_PATH_3].state = static_cast<e_path_state>(state);
                const bool slice = (flags & 1) && state == GIF_PATH_IMAGE;
                const bool ready = (flags & 14) == 0;
                const bool masked = (flags & 48) && (state == GIF_PATH_IDLE || state == GIF_PATH_WAIT);
                const unsigned expected =
                    (ready && (path == 0 || path == 1 || (path == 3 && slice)) ? 1u : 0u) |
                    (ready && (path == 0 || path == 2 || (path == 3 && slice)) ? 2u : 0u) |
                    (ready && (path == 0 || path == 2) ? 4u : 0u) |
                    (ready && ((path == 0 && !masked) || path == 3) ? 8u : 0u) |
                    (slice ? 16u : 0u) | (ready ? 32u : 0u) | (masked ? 64u : 0u);
                const unsigned actual = unsigned(unit.CanDoPath1()) |
                    (unsigned(unit.CanDoPath2()) << 1) | (unsigned(unit.CanDoPath2HL()) << 2) |
                    (unsigned(unit.CanDoPath3()) << 3) | (unsigned(unit.CanDoP3Slice()) << 4) |
                    (unsigned(unit.CanDoGif()) << 5) | (unsigned(unit.Path3Masked()) << 6);
                errors += actual != expected;
                std::cout << "G " << path << ' ' << state << ' ' << flags << ' '
                          << actual << ' ' << expected << '\n';
                ++gif;
            }
        }
    }
    std::cout << "S " << writes << ' ' << pending << ' ' << gif << ' '
              << reserved_differences << ' ' << errors << '\n';
    return errors == 0 && writes == 1296 && pending == 8192 && gif == 1024 ? 0 : 1;
}
