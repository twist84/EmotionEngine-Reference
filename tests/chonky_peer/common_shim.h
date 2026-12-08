#pragma once
// Minimal original dependency adapter, not the peer's common.h.
// Only EE Timer::step is exercised; no IOP template is instantiated.
#include <concepts>
#include <cstdint>
#include <cstdlib>
using u16 = std::uint16_t;
using u32 = std::uint32_t;
namespace Helpers
{
[[noreturn]] inline void Panic(const char*)
{
    std::abort();
}
}
