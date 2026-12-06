#pragma once

#include <ee_reference/reference.hpp>

namespace ee_reference
{
// A source-observed constructor field constraint, not a normative
// instruction-legality or implementation-support classification.
struct s_encoding_observation
{
    std::string_view name;
    std::uint32_t zero_mask;
    std::string_view source_file;
    unsigned source_line;
};

inline constexpr std::string_view encoding_observation_revision =
    "4c787f8adcfa426031bd892c76ffc68368d3894e";

inline constexpr s_encoding_observation encoding_observations[] =
{
    {"lui", 0x03e00000u, "mips.sinc", 378},
    {"sll", 0x03e00000u, "mips.sinc", 554},
    {"srl", 0x03e00000u, "mips.sinc", 600},
    {"sra", 0x03e00000u, "mips.sinc", 587},
    {"dsll", 0x03e00000u, "mips.sinc", 224},
    {"dsll32", 0x03e00000u, "mips.sinc", 229},
    {"dsrl", 0x03e00000u, "mips.sinc", 257},
    {"dsrl32", 0x03e00000u, "mips.sinc", 262},
    {"dsra", 0x03e00000u, "mips.sinc", 239},
    {"bgtz", 0x001f0000u, "mips.sinc", 103},
    {"bgtzl", 0x001f0000u, "mips.sinc", 110},
    {"blez", 0x001f0000u, "mips.sinc", 117},
    {"blezl", 0x001f0000u, "mips.sinc", 124},
    {"add", 0x000007c0u, "mips.sinc", 10},
    {"addu", 0x000007c0u, "mips.sinc", 35},
    {"and", 0x000007c0u, "mips.sinc", 41},
    {"dadd", 0x000007c0u, "mips.sinc", 182},
    {"daddu", 0x000007c0u, "mips.sinc", 197},
    {"dsrav", 0x000007c0u, "mips.sinc", 252},
    {"dsrlv", 0x000007c0u, "mips.sinc", 267},
    {"dsub", 0x000007c0u, "mips.sinc", 272},
    {"dsubu", 0x000007c0u, "mips.sinc", 277},
    {"nor", 0x000007c0u, "mips.sinc", 485},
    {"or", 0x000007c0u, "mips.sinc", 492},
    {"sllv", 0x000007c0u, "mips.sinc", 560},
    {"slt", 0x000007c0u, "mips.sinc", 567},
    {"sltu", 0x000007c0u, "mips.sinc", 582},
    {"srav", 0x000007c0u, "mips.sinc", 593},
    {"srlv", 0x000007c0u, "mips.sinc", 606},
    {"sub", 0x000007c0u, "mips.sinc", 613},
    {"subu", 0x000007c0u, "mips.sinc", 619},
    {"xor", 0x000007c0u, "mips.sinc", 760},
    {"divu", 0x0000ffc0u, "mips.sinc", 216},
    {"mfhi", 0x03ff07c0u, "mips.sinc", 421},
    {"mflo", 0x03ff07c0u, "mips.sinc", 426},
    {"mthi", 0x001fffc0u, "mips.sinc", 445},
    {"mtlo", 0x001fffc0u, "mips.sinc", 450},
    {"cvt_s", 0x001f0000u, "cop1.sinc", 112},
    {"cvt_w", 0x001f0000u, "cop1.sinc", 117},
    {"mov_s", 0x001f0000u, "cop1.sinc", 152},
    {"neg_s", 0x001f0000u, "cop1.sinc", 188},
    {"sqrt_s", 0x0000f800u, "cop1.sinc", 197},
};

enum class e_encoding_observation_status
{
    no_observation, selector_mismatch, matches_observed_fields, outside_observed_fields
};

constexpr const s_encoding_observation* find_encoding_observation(const s_instruction& instruction)
{
    if (instruction.domain == e_domain::r5900)
    {
        for (const auto& rule : encoding_observations)
        {
            if (rule.name == instruction.name)
            {
                return &rule;
            }
        }
    }
    return nullptr;
}

constexpr e_encoding_observation_status observe_encoding_fields(
    const s_instruction& instruction, std::uint32_t word)
{
    if ((word & instruction.mask) != instruction.value)
    {
        return e_encoding_observation_status::selector_mismatch;
    }
    const auto* observation = find_encoding_observation(instruction);
    if (!observation)
    {
        return e_encoding_observation_status::no_observation;
    }
    return (word & observation->zero_mask) == 0u
        ? e_encoding_observation_status::matches_observed_fields
        : e_encoding_observation_status::outside_observed_fields;
}
}
