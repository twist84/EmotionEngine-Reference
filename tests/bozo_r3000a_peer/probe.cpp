// Original isolated adapter for the pinned BozoEngine PS1 helper header.
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>

#include <bozo/ps1/recomp.h>

static_assert(std::endian::native == std::endian::little);
uint8_t g_ram[kRamSize]{};
uint8_t g_scratch[1024]{};
uint32_t g_watchLo = 0;
uint32_t g_watchLen = 0;

uint32_t io_read(uint32_t, int)
{
    std::abort();
}

void io_write(uint32_t, uint32_t, int)
{
    std::abort();
}

void rt_watch(uint32_t, uint32_t, int)
{
    std::abort();
}

int main()
{
    constexpr uint32_t base = 0x100;
    std::string op;
    uint32_t offset = 0;
    uint32_t first = 0;
    uint32_t second = 0;
    uint32_t value = 0;
    for (; std::cin >> op >> offset >> first >> second >> value;)
    {
        if (offset > 3)
        {
            return 2;
        }
        g_ram[base - 1] = 0xA5;
        g_ram[base + 8] = 0x5A;
        for (uint32_t i = 0; i < 4; ++i)
        {
            g_ram[base + i] = static_cast<uint8_t>(first >> (8 * i));
            g_ram[base + 4 + i] = static_cast<uint8_t>(second >> (8 * i));
        }
        Ctx ctx{};
        ctx.hi = 0x12345678;
        ctx.lo = 0x87654321;
        uint32_t result = value;
        const uint32_t address = base + offset;
        if (op == "lwl")
        {
            result = rt_lwl(address, value);
        }
        else if (op == "lwr")
        {
            result = rt_lwr(address, value);
        }
        else if (op == "swl")
        {
            rt_swl(address, value);
        }
        else if (op == "swr")
        {
            rt_swr(address, value);
        }
        else if (op == "load_lr")
        {
            result = rt_lwr(address, rt_lwl(address + 3, value));
        }
        else if (op == "load_rl")
        {
            result = rt_lwl(address + 3, rt_lwr(address, value));
        }
        else if (op == "store_lr")
        {
            rt_swl(address + 3, value);
            rt_swr(address, value);
        }
        else if (op == "store_rl")
        {
            rt_swr(address, value);
            rt_swl(address + 3, value);
        }
        else if (op == "div")
        {
            rt_div(&ctx, first, second);
        }
        else if (op == "divu")
        {
            rt_divu(&ctx, first, second);
        }
        else
        {
            return 3;
        }

        uint32_t observed_first = 0;
        uint32_t observed_second = 0;
        for (uint32_t i = 0; i < 4; ++i)
        {
            observed_first |= static_cast<uint32_t>(g_ram[base + i]) << (8 * i);
            observed_second |= static_cast<uint32_t>(g_ram[base + 4 + i]) << (8 * i);
        }
        std::cout << op << '\t' << offset << '\t' << first << '\t' << second << '\t'
                  << value << '\t' << result << '\t' << observed_first << '\t'
                  << observed_second << '\t' << ctx.hi << '\t' << ctx.lo << '\t'
                  << static_cast<unsigned>(g_ram[base - 1]) << '\t'
                  << static_cast<unsigned>(g_ram[base + 8]) << '\n';
    }
    return std::cin.eof() && std::cout ? 0 : 4;
}
