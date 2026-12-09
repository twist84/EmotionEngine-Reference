// Original controlled execution adapter for generated synthetic leaves.
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <bozo/ps1/recomp.h>
#include "cases.inc"

uint8_t g_ram[kRamSize]{};
uint8_t g_scratch[1024]{};
uint32_t g_watchLo = 0;
uint32_t g_watchLen = 0;
uint32_t g_fnStack[1024]{};
uint32_t g_raStack[1024]{};
uint32_t g_fnDepth = 0;
uint32_t g_breakFn = 0;
bool g_rtResume = false;
static uint32_t jump_target = 0;
static uint32_t call_target = 0;
static uint32_t call_link = 0;
static uint32_t call_argument = 0;

uint32_t io_read(uint32_t, int) { std::abort(); }
void io_write(uint32_t, uint32_t, int) { std::abort(); }
void rt_watch(uint32_t, uint32_t, int) { std::abort(); }
void rt_break_hit(Ctx *) { std::abort(); }
uint32_t rt_resume_key() { std::abort(); }
void rt_resume_call(Ctx *) { std::abort(); }
void rt_resume_fail(Ctx *) { std::abort(); }
void rt_events(Ctx *) { std::abort(); }

void rt_call(Ctx *c, uint32_t target)
{
    call_target = target;
    call_link = c->r[31];
    call_argument = c->r[2];
    c->ret = c->r[31];
}

void rt_jump(Ctx *, uint32_t target)
{
    jump_target = target;
}

uint32_t rt_mfc0(Ctx *, uint32_t)
{
    return 0x100;
}

int main()
{
    for (const auto &test : cases)
    {
        Ctx ctx{};
        ctx.budget = 100;
        ctx.r[4] = 0x100;
        ctx.r[8] = 0x104;
        ctx.r[9] = 0x100;
        ctx.r[11] = 0x7fffffff;
        ctx.r[12] = 1;
        ctx.r[13] = 0x80000000;
        ctx.r[16] = ctx.r[31] = 0x80020000;
        wr32(0x100, 0x100);
        wr32(0x104, 0x22222222);
        jump_target = call_target = call_link = call_argument = 0;
        test.fn(&ctx);
        if (g_fnDepth != 0)
        {
            return 2;
        }
        std::cout << test.name;
        for (const auto reg : {0, 2, 8, 9, 10, 31})
        {
            std::cout << '\t' << ctx.r[reg];
        }
        std::cout << '\t' << ctx.ret << '\t' << jump_target << '\t'
                  << call_target << '\t' << call_link << '\t' << call_argument << '\n';
    }
    return std::cout ? 0 : 3;
}
