#pragma once
// Original minimal resource adapter for exact isolated method bodies.
// No claim to reproduce upstream resource classes or instruction dispatch.
#include <array>
#include <cstdint>
#include <limits>

using sword=std::int32_t;
using uword=std::uint32_t;
using sdword=std::int64_t;
using udword=std::uint64_t;
constexpr auto VALUE_SWORD_MIN=std::numeric_limits<sword>::min();

struct s_word_bank
{
    std::array<udword,2> words{};
    uword read_uword(unsigned index) const
    {
        return static_cast<uword>(words.at(index/2u)>>(32u*(index%2u)));
    }
    void write_udword(unsigned index,udword value)
    {
        words.at(index)=value;
    }
};

struct s_resources
{
    struct
    {
        struct
        {
            struct
            {
                std::array<s_word_bank,32> gpr{};
                s_word_bank lo,hi;
            } r5900;
        } core;
    } ee;
};

struct s_core
{
    s_resources resources;
    s_resources& get_resources() { return resources; }
};

struct EeCoreInstruction
{
    unsigned rs() const { return 1u; }
    unsigned rt() const { return 2u; }
};

struct CEeCoreInterpreter
{
    s_core* core;
    void DIV(EeCoreInstruction);
    void DIV1(EeCoreInstruction);
    void DIVU(EeCoreInstruction);
    void DIVU1(EeCoreInstruction);
};
