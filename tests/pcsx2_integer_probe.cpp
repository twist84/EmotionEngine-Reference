// Original restricted GPR-only adapter to the pinned PCSX2 handlers.
#include "pcsx2/R5900.h"
#include "pcsx2/R5900OpcodeTables.h"

#include <algorithm>
#include <array>
#include <bit>
#include <charconv>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>

// Exact original public state type; no substitute emulator/device implementation.
alignas(16) cpuRegistersPack _cpuRegistersPack{};
namespace op = R5900::Interpreter::OpcodeImpl;

constexpr std::array<std::uint32_t,32> selectors{
    0x21u,0x23u,0x2du,0x2fu,0x24u,0x25u,0x26u,0x27u,0x2au,0x2bu,
    0x70000008u,0x70000048u,0x70000108u,0x70000148u,0x70000208u,0x70000248u,
    0x70000408u,0x70000448u,0x70000508u,0x70000548u,0x70000608u,0x70000648u,
    0x70000428u,0x70000468u,0x70000528u,0x70000568u,0x70000628u,0x70000668u,
    0x70000489u,0x700004a9u,0x700004c9u,0x700004e9u};

constexpr std::array<void(*)(),32> handlers{
    op::ADDU, op::SUBU, op::DADDU, op::DSUBU, op::AND, op::OR, op::XOR, op::NOR, op::SLT, op::SLTU, op::MMI::PADDW, op::MMI::PSUBW, op::MMI::PADDH, op::MMI::PSUBH, op::MMI::PADDB, op::MMI::PSUBB, op::MMI::PADDSW, op::MMI::PSUBSW, op::MMI::PADDSH, op::MMI::PSUBSH, op::MMI::PADDSB, op::MMI::PSUBSB, op::MMI::PADDUW, op::MMI::PSUBUW, op::MMI::PADDUH, op::MMI::PSUBUH, op::MMI::PADDUB, op::MMI::PSUBUB, op::MMI::PAND, op::MMI::POR, op::MMI::PXOR, op::MMI::PNOR};

bool read_word(const std::string& text,std::uint64_t& value)
{
    const auto parsed = std::from_chars(text.data(),text.data()+text.size(),value,16);
    return text.size() == 16u && parsed.ec == std::errc{} && parsed.ptr == text.data()+text.size();
}

int main()
{
    static_assert(std::endian::native == std::endian::little);
    // Only the reviewed pure register instructions can be dispatched. No
    // memory, COP, exception, control-flow or device operation is permitted.
    // Only reviewed GPR handlers are called, never the full core decoder.
    auto& cpu = cpuRegs;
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
        const auto found = std::find(selectors.begin(),selectors.end(),selector);
        if (found == selectors.end())
        {
            return 2;
        }
        const auto rd = (opcode >> 11u) & 31u;
        cpu = {};
        cpu.code = opcode;
        std::array<std::array<std::uint64_t,2>,32> before{};
        for (int reg = 1; reg < 32; ++reg)
        {
            const auto i = static_cast<std::size_t>(reg);
            before[i] = {0xdead000000000000ULL+i,0xbeef000000000000ULL+i};
            if (reg <= 3)
            {
                before[i] = {values[2u*i-1u],values[2u*i]};
            }
            cpu.GPR.r[i].UD[0] = before[i][0];
            cpu.GPR.r[i].UD[1] = before[i][1];
        }
        handlers[static_cast<std::size_t>(found-selectors.begin())]();
        if (cpu.code != opcode)
        {
            return 4;
        }
        std::uint32_t changed{};
        for (int reg = 0; reg < 32; ++reg)
        {
            const auto i = static_cast<std::size_t>(reg);
            if ((i == 0u || i != rd) &&
                (cpu.GPR.r[i].UD[0] != before[i][0] ||
                 cpu.GPR.r[i].UD[1] != before[i][1]))
            {
                changed |= std::uint32_t{1} << i;
            }
        }
        const auto dest = static_cast<std::size_t>(rd);
        std::cout << std::hex << std::setfill('0') << std::setw(8) << count++
            << ' ' << std::setw(16) << cpu.GPR.r[dest].UD[0]
            << ' ' << std::setw(16) << cpu.GPR.r[dest].UD[1]
            << ' ' << std::setw(8) << changed << '\n';
    }
    return std::cin.eof() && std::cout && count != 0u ? 0 : 3;
}
