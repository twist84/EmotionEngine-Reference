#include <ee_reference/primary_device_constraints.hpp>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string_view>

// Original bounded device adapter. VIF queue and stall state are supplied
// by each fixture, not computed by a VIF parser or physical FIFO.
namespace ps2
{
inline constexpr unsigned kRamSize = 65536u, kScratchpadSize = 16384u;
inline std::uint8_t g_ram[kRamSize]{}, g_spr[kScratchpadSize]{};
inline std::uint8_t g_vu0_code[4096]{}, g_vu0_mem[4096]{}, g_vu1_code[16384]{}, g_vu1_mem[16384]{};
inline unsigned interrupts = 0u, idle_calls = 0u;
inline bool stalled = false;
inline std::size_t residual = 0u;
inline void flush_vu_thread() { std::abort(); }
inline void watch_span(std::uint32_t, std::size_t, const char*) { std::abort(); }
namespace kernel { inline int current_thread() { return 0; } inline bool in_handler() { return false; } }
namespace vif
{
inline bool stalled(int) { return ps2::stalled; }
inline std::size_t queued_words(int) { return residual; }
inline void transfer(int, const std::uint8_t*, std::uint32_t) {}
}
namespace gif { inline void transfer(int, const std::uint8_t*, std::uint32_t) { std::abort(); } inline void vif1_idle() { ++idle_calls; } }
namespace gs { inline void read_image(std::uint8_t*, unsigned) { std::abort(); } }
namespace ipu { inline void dma_started(int) { std::abort(); } }
namespace hw { inline void dmac_raise(unsigned channel) { interrupts |= 1u << channel; } }
namespace state
{
struct Stream
{
    void tag(const char*) { std::abort(); }
    template<typename T> void pod(T&) { std::abort(); }
    bool loading() { std::abort(); }
};
}
}

#ifndef NATIVE_ONLY
#include "dmac.cpp"
#endif

namespace
{
void check(bool condition, const char* label)
{
    if (!condition)
    {
        std::cerr << label << '\n';
        std::exit(1);
    }
}

#ifndef NATIVE_ONLY
void put_tag(unsigned address, unsigned qwc, unsigned id, bool irq)
{
    const std::uint32_t word = qwc | (id << 28u) | (irq ? 0x80000000u : 0u);
    for (unsigned i = 0u; i < 4u; ++i)
    {
        ps2::g_ram[address + i] = static_cast<std::uint8_t>(word >> (8u * i));
    }
}

void reset()
{
    ps2::dmac::reset();
    std::fill_n(ps2::g_ram, ps2::kRamSize, std::uint8_t{0});
    std::fill_n(ps2::g_spr, ps2::kScratchpadSize, std::uint8_t{0xa5});
    ps2::interrupts = ps2::idle_calls = 0u;
    ps2::stalled = false;
    ps2::residual = 0u;
}

void vif_case(bool updated, unsigned unit, unsigned capacity, unsigned count, bool stall, unsigned mode)
{
    reset();
    ps2::stalled = stall;
    ps2::residual = count;
    const auto base = 0x10008000u + unit * 0x1000u;
    constexpr unsigned address = 0x1000u, qwc = 20u;
    unsigned chcr = 0x101u;
    const bool terminal = mode != 3u;
    if (mode == 0u)
    {
        ps2::dmac::write(base + 0x10u, address);
        ps2::dmac::write(base + 0x20u, qwc);
    }
    else if (mode == 4u)
    {
        chcr |= 4u | (7u << 28u);
        ps2::dmac::write(base + 0x10u, address);
        ps2::dmac::write(base + 0x20u, qwc);
    }
    else
    {
        chcr |= 4u;
        if (mode == 2u)
        {
            chcr |= 0x80u;
        }
        put_tag(address, qwc, mode == 1u ? 7u : 1u, mode == 2u);
        put_tag(address + 16u + qwc * 16u, 0u, 7u, false);
        ps2::dmac::write(base + 0x30u, address);
    }
    ps2::dmac::write(base, chcr);
    const bool done = (ps2::dmac::read(base) & 0x100u) == 0u;
    const bool expected = !stall || (updated && terminal && count <= capacity);
    check(done == expected && ps2::interrupts == (done ? 1u << unit : 0u) &&
        ps2::idle_calls == (done && unit == 1u ? 1u : 0u), "VIF terminal completion");
    if (!done)
    {
        ps2::stalled = false;
        ps2::residual = 0u;
        ps2::dmac::resume(static_cast<int>(unit));
        check((ps2::dmac::read(base) & 0x100u) == 0u && ps2::interrupts == (1u << unit), "resume");
    }
    std::cout << "vif " << unit << ' ' << count << ' ' << stall << ' ' << mode << ' ' << done << '\n';
}

void spr_case(bool updated, unsigned start, unsigned qwc, bool tte)
{
    reset();
    constexpr unsigned base = 0x1000d400u, address = 0x1000u;
    put_tag(address, qwc, 7u, false);
    for (unsigned i = 4u; i < 16u + qwc * 16u; ++i)
    {
        ps2::g_ram[address + i] = static_cast<std::uint8_t>(i + 1u);
    }
    std::array<std::uint8_t, ps2::kScratchpadSize> expected;
    expected.fill(0xa5u);
    const unsigned tag_bytes = updated && tte ? 16u : 0u;
    for (unsigned i = 0u; i < tag_bytes; ++i)
    {
        expected[(start + i) % expected.size()] = ps2::g_ram[address + i];
    }
    for (unsigned i = 0u; i < qwc * 16u; ++i)
    {
        expected[(start + tag_bytes + i) % expected.size()] = ps2::g_ram[address + 16u + i];
    }
    ps2::dmac::write(base + 0x80u, start);
    ps2::dmac::write(base + 0x30u, address);
    ps2::dmac::write(base, 0x104u | (tte ? 0x40u : 0u));
    const auto end = ps2::dmac::read(base + 0x80u);
    check(std::equal(expected.begin(), expected.end(), ps2::g_spr) &&
        end == (start + tag_bytes + qwc * 16u) % expected.size() &&
        ps2::dmac::read(base + 0x20u) == 0u &&
        (ps2::dmac::read(base) & 0x100u) == 0u && ps2::interrupts == (1u << 9u), "SPR tag/payload order");
    std::cout << "spr " << start << ' ' << qwc << ' ' << tte << ' ' << end << '\n';
}
#endif
}

int main(int argc, char** argv)
{
    using namespace ee_reference::devices;
#ifdef NATIVE_ONLY
    (void)argc;
    (void)argv;
#else
    check(argc == 2 && (std::string_view(argv[1]) == "old" || std::string_view(argv[1]) == "new"), "mode");
    const bool updated = std::string_view(argv[1]) == "new";
#endif
    for (unsigned unit = 0u; unit < 2u; ++unit)
    {
        const auto status = specified_vif_status(unit, 0u);
        check(status && status->fifo_capacity == (unit == 0u ? 8u : 16u), "primary capacity");
        const unsigned capacity = status->fifo_capacity * 4u;
        for (unsigned count = status->fifo_capacity - 1u; count <= status->fifo_capacity + 1u; ++count)
        {
            const auto fqc = specified_vif_status(unit, count << 24u);
            check(fqc && fqc->fifo_qwords == count && fqc->fifo_count_documented == (count <= status->fifo_capacity), "primary FQC boundary");
        }
        std::cout << "capacity " << unit << ' ' << capacity << '\n';
#ifndef NATIVE_ONLY
        for (unsigned count = capacity - 1u; count <= capacity + 1u; ++count)
        {
            for (bool stall : {false, true})
            {
                for (unsigned mode = 0u; mode < 5u; ++mode)
                {
                    vif_case(updated, unit, capacity, count, stall, mode);
                }
            }
        }
#endif
    }
#ifndef NATIVE_ONLY
    for (unsigned start : {0u, 0x3fe0u, 0x3ff0u})
    {
        for (unsigned qwc = 0u; qwc < 3u; ++qwc)
        {
            for (bool tte : {false, true})
            {
                spr_case(updated, start, qwc, tte);
            }
        }
    }
#endif
}
