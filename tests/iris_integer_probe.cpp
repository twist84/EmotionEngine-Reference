// Original restricted instruction-fetch adapter to the pinned Iris EE interpreter.
#include "ee/ee_def.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <charconv>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>

constexpr std::array<std::uint32_t,32> selectors{
    0x21u,0x23u,0x2du,0x2fu,0x24u,0x25u,0x26u,0x27u,0x2au,0x2bu,
    0x70000008u,0x70000048u,0x70000108u,0x70000148u,0x70000208u,0x70000248u,
    0x70000408u,0x70000448u,0x70000508u,0x70000548u,0x70000608u,0x70000648u,
    0x70000428u,0x70000468u,0x70000528u,0x70000568u,0x70000628u,0x70000668u,
    0x70000489u,0x700004a9u,0x700004c9u,0x700004e9u};

bool read_word(const std::string& text,std::uint64_t& value)
{
    const auto parsed = std::from_chars(text.data(),text.data()+text.size(),value,16);
    return text.size() == 16u && parsed.ec == std::errc{} && parsed.ptr == text.data()+text.size();
}

// The isolated build links real EE/VU handlers. XGKICK is outside the
// allowlist and any accidental GIF access must terminate rather than succeed.
extern "C" void ps2_gif_fifo_write(struct ps2_gif*,uint128_t,int)
{
    std::abort();
}

struct s_fetch
{
    std::uint32_t opcode{};
    unsigned reads{};
};

std::uint64_t fetch32(void* opaque,std::uint32_t address)
{
    auto& fetch = *static_cast<s_fetch*>(opaque);
    if (address != 0x1000u || fetch.reads != 0u)
    {
        std::abort();
    }
    ++fetch.reads;
    return fetch.opcode;
}

std::uint64_t unexpected_read(void*,std::uint32_t)
{
    std::abort();
}

uint128_t unexpected_read128(void*,std::uint32_t)
{
    std::abort();
}

void unexpected_write(void*,std::uint32_t,std::uint64_t)
{
    std::abort();
}

void unexpected_write128(void*,std::uint32_t,uint128_t)
{
    std::abort();
}

int main()
{
    static_assert(std::endian::native == std::endian::little);
    // Only the reviewed pure register instructions can be dispatched. No
    // memory, COP, exception, control-flow or device operation is permitted.
    s_fetch fetch{};
    const ee_bus_s bus{&fetch,unexpected_read,unexpected_read,fetch32,unexpected_read,
        unexpected_read128,unexpected_write,unexpected_write,unexpected_write,unexpected_write,
        unexpected_write128};
    std::unique_ptr<ee_state,decltype(&ee_destroy)> cpu(ee_create(),ee_destroy);
    ee_init(cpu.get(),nullptr,nullptr,32*1024*1024,bus);
    ee_reset(cpu.get());
    std::array<std::string,7> fields;
    std::size_t count{};
    for (; std::cin >> fields[0];)
    {
        std::array<std::uint64_t,7> values{};
        if (count >= 65536u)
        {
            return 1;
        }
        for (std::size_t i = 0u; i < fields.size(); ++i)
        {
            if ((i != 0u && !(std::cin >> fields[i])) || !read_word(fields[i],values[i]))
            {
                return 1;
            }
        }
        if (values[0] > 0xffffffffu)
        {
            return 2;
        }
        const auto opcode = static_cast<std::uint32_t>(values[0]);
        const auto selector = opcode & 0xfc0007ffu;
        if (std::find(selectors.begin(),selectors.end(),selector) == selectors.end())
        {
            return 2;
        }
        const auto rd = (opcode >> 11u) & 31u;
        // Only pure GPR handlers are permitted. Reinitialise all GPRs and
        // the single-step control state; no cached block or guest OS is used.
        fetch = {opcode,0u};
        cpu->pc = 0x80001000u;
        cpu->next_pc = cpu->pc+4u;
        cpu->prev_pc = 0u;
        cpu->status = 0u;
        cpu->cause = 0u;
        cpu->count = 0u;
        cpu->total_cycles = 0u;
        cpu->exception = 0;
        cpu->branch = 0;
        cpu->branch_taken = 0;
        cpu->delay_slot = 0;
        cpu->r[0] = {};
        std::array<std::array<std::uint64_t,2>,32> before{};
        for (int reg = 1; reg < 32; ++reg)
        {
            const auto i = static_cast<std::size_t>(reg);
            before[i] = {0xdead000000000000ULL+i,0xbeef000000000000ULL+i};
            if (reg <= 3)
            {
                before[i] = {values[2u*i-1u],values[2u*i]};
            }
            cpu->r[i].u64[0] = before[i][0];
            cpu->r[i].u64[1] = before[i][1];
        }
        if (ee_step(cpu.get()) != 1 || fetch.reads != 1u || cpu->opcode != opcode ||
            cpu->prev_pc != 0x80001000u || cpu->pc != 0x80001004u ||
            cpu->next_pc != 0x80001008u || cpu->exception != 0 ||
            cpu->branch != 0 || cpu->delay_slot != 0 || cpu->total_cycles != 1u ||
            cpu->count != 1u || cpu->status != 0u || cpu->cause != 0u)
        {
            return 4;
        }
        std::uint32_t changed{};
        for (int reg = 0; reg < 32; ++reg)
        {
            const auto i = static_cast<std::size_t>(reg);
            if ((i == 0u || i != rd) &&
                (cpu->r[i].u64[0] != before[i][0] ||
                 cpu->r[i].u64[1] != before[i][1]))
            {
                changed |= std::uint32_t{1} << i;
            }
        }
        const auto dest = static_cast<std::size_t>(rd);
        std::cout << std::hex << std::setfill('0') << std::setw(8) << count++
            << ' ' << std::setw(16) << cpu->r[dest].u64[0]
            << ' ' << std::setw(16) << cpu->r[dest].u64[1]
            << ' ' << std::setw(8) << changed << '\n';
    }
    return std::cin.eof() && std::cout && count != 0u ? 0 : 3;
}
