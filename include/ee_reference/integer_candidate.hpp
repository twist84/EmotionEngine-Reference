#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

namespace ee_reference
{
// Numerical limbs, independent of host byte order or union layout.
using s_integer_gpr = std::array<std::uint64_t,2>; // low 64, high 64
struct s_integer_local_state
{
    std::array<s_integer_gpr,32> gpr{};

    constexpr s_integer_gpr read(unsigned reg) const
    {
        return reg == 0u ? s_integer_gpr{} : gpr[reg];
    }
};

enum class e_integer_local_status { completed, unsupported, invalid_fields };

namespace integer_candidate_detail
{
enum class e_op { add, sub, bit_and, bit_or, bit_xor, bit_nor, slt, sltu };
enum class e_mode { scalar32, scalar64, wrap, signed_saturate, unsigned_saturate, packed_logic };

struct s_operation
{
    std::uint32_t value;
    e_op op;
    e_mode mode;
    unsigned width;
};

using o = e_op;
using m = e_mode;
inline constexpr s_operation operations[]{
    {0x21u,o::add,m::scalar32,32},{0x23u,o::sub,m::scalar32,32},
    {0x2du,o::add,m::scalar64,64},{0x2fu,o::sub,m::scalar64,64},
    {0x24u,o::bit_and,m::scalar64,64},{0x25u,o::bit_or,m::scalar64,64},
    {0x26u,o::bit_xor,m::scalar64,64},{0x27u,o::bit_nor,m::scalar64,64},
    {0x2au,o::slt,m::scalar64,64},{0x2bu,o::sltu,m::scalar64,64},
    {0x70000008u,o::add,m::wrap,32},{0x70000048u,o::sub,m::wrap,32},
    {0x70000108u,o::add,m::wrap,16},{0x70000148u,o::sub,m::wrap,16},
    {0x70000208u,o::add,m::wrap,8},{0x70000248u,o::sub,m::wrap,8},
    {0x70000408u,o::add,m::signed_saturate,32},{0x70000448u,o::sub,m::signed_saturate,32},
    {0x70000508u,o::add,m::signed_saturate,16},{0x70000548u,o::sub,m::signed_saturate,16},
    {0x70000608u,o::add,m::signed_saturate,8},{0x70000648u,o::sub,m::signed_saturate,8},
    {0x70000428u,o::add,m::unsigned_saturate,32},{0x70000468u,o::sub,m::unsigned_saturate,32},
    {0x70000528u,o::add,m::unsigned_saturate,16},{0x70000568u,o::sub,m::unsigned_saturate,16},
    {0x70000628u,o::add,m::unsigned_saturate,8},{0x70000668u,o::sub,m::unsigned_saturate,8},
    {0x70000489u,o::bit_and,m::packed_logic,64},{0x700004a9u,o::bit_or,m::packed_logic,64},
    {0x700004c9u,o::bit_xor,m::packed_logic,64},{0x700004e9u,o::bit_nor,m::packed_logic,64}
};

constexpr std::uint64_t binary(e_op op,std::uint64_t a,std::uint64_t b)
{
    switch (op)
    {
    case o::add: return a+b;
    case o::sub: return a-b;
    case o::bit_and: return a&b;
    case o::bit_or: return a|b;
    case o::bit_xor: return a^b;
    case o::bit_nor: return ~(a|b);
    case o::slt: return (a^0x8000000000000000ULL) < (b^0x8000000000000000ULL);
    case o::sltu: return a<b;
    }
    return 0;
}

constexpr std::int64_t signed_lane(std::uint64_t raw,unsigned width)
{
    const auto sign = std::uint64_t{1} << (width-1u);
    return static_cast<std::int64_t>(raw) -
        ((raw & sign) != 0u ? static_cast<std::int64_t>(sign*2u) : 0);
}

constexpr std::uint64_t packed(const s_operation& entry,std::uint64_t a,std::uint64_t b)
{
    if (entry.mode == m::packed_logic)
    {
        return binary(entry.op,a,b);
    }
    const auto mask = (std::uint64_t{1} << entry.width)-1u;
    const auto sign = std::int64_t{1} << (entry.width-1u);
    std::uint64_t result = 0;
    for (unsigned shift = 0u; shift < 64u; shift += entry.width)
    {
        const auto x = (a >> shift) & mask;
        const auto y = (b >> shift) & mask;
        auto lane = binary(entry.op,x,y);
        if (entry.mode != m::wrap)
        {
            const auto lhs = entry.mode == m::signed_saturate ?
                signed_lane(x,entry.width) : static_cast<std::int64_t>(x);
            const auto rhs = entry.mode == m::signed_saturate ?
                signed_lane(y,entry.width) : static_cast<std::int64_t>(y);
            const auto value = entry.op == o::add ? lhs+rhs : lhs-rhs;
            const auto lo = entry.mode == m::signed_saturate ? -sign : std::int64_t{0};
            const auto hi = entry.mode == m::signed_saturate ? sign-1 :
                static_cast<std::int64_t>(mask);
            lane = static_cast<std::uint64_t>(std::clamp(value,lo,hi));
        }
        result |= (lane & mask) << shift;
    }
    return result;
}
}

// Scoped pure GPR operation candidate, not a CPU interpreter.
// No memory, PC, timing, exceptions, HI/LO, or other instruction effects.
// Reject noncanonical scalar reserved fields even for a discarded GPR0 write.
constexpr e_integer_local_status retire_integer_candidate(s_integer_local_state& state,std::uint32_t word)
{
    using namespace integer_candidate_detail;
    using status = e_integer_local_status;
    const auto opcode = word >> 26u;
    if (opcode != 0u && opcode != 0x1cu)
    {
        return status::unsupported;
    }
    const auto selector = word & (opcode == 0u ? 0xfc00003fu : 0xfc0007ffu);
    for (const auto& entry : operations)
    {
        if (entry.value != selector)
        {
            continue;
        }
        if (opcode == 0u && (word & 0x7c0u) != 0u)
        {
            return status::invalid_fields;
        }
        const auto rd = (word >> 11u) & 31u;
        if (rd == 0u)
        {
            return status::completed;
        }
        const auto a = state.read((word >> 21u) & 31u);
        const auto b = state.read((word >> 16u) & 31u);
        auto value = state.gpr[rd];
        if (entry.mode == m::scalar32)
        {
            const auto low = static_cast<std::uint32_t>(binary(entry.op,a[0],b[0]));
            value[0] = std::uint64_t{low} | ((low & 0x80000000u) != 0u ?
                0xffffffff00000000ULL : 0ULL);
        }
        else if (entry.mode == m::scalar64)
        {
            value[0] = binary(entry.op,a[0],b[0]);
        }
        else
        {
            for (unsigned limb = 0u; limb < 2u; ++limb)
            {
                value[limb] = packed(entry,a[limb],b[limb]);
            }
        }
        state.gpr[rd] = value;
        return status::completed;
    }
    return status::unsupported;
}
}
