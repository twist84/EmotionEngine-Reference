#pragma once

#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string_view>
#include <system_error>

namespace ee_reference::analysis
{
// Pinned ps2gdb 90-slot profile, not a generic GDB target description.
// Values describe the wire payload, not a complete saved EE context.
inline constexpr std::size_t ps2gdb_register_count=90u;
inline constexpr std::size_t ps2gdb_register_hex_size=16u;
inline constexpr std::size_t ps2gdb_payload_hex_size=
    ps2gdb_register_count*ps2gdb_register_hex_size;

enum class e_ps2gdb_slot_kind
{
    gpr_low64, lo_low64, hi_low64, cop0, fpr, fcr, opaque, cop0_shadow
};

struct s_ps2gdb_slot
{
    e_ps2gdb_slot_kind kind;
    unsigned index;
    unsigned source_bits; // saved-field width, not wire width or validity
};

constexpr std::optional<s_ps2gdb_slot> ps2gdb_slot(unsigned slot)
{
    using k=e_ps2gdb_slot_kind;
    if (slot<32u)
    {
        return s_ps2gdb_slot{k::gpr_low64,slot,64u};
    }
    switch (slot)
    {
    case 32u: return s_ps2gdb_slot{k::cop0,12u,32u};
    case 33u: return s_ps2gdb_slot{k::lo_low64,0u,64u};
    case 34u: return s_ps2gdb_slot{k::hi_low64,0u,64u};
    case 35u: return s_ps2gdb_slot{k::cop0,8u,32u};
    case 36u: return s_ps2gdb_slot{k::cop0,13u,32u};
    case 37u: return s_ps2gdb_slot{k::cop0,14u,32u};
    case 70u: return s_ps2gdb_slot{k::fcr,31u,32u};
    case 71u: return s_ps2gdb_slot{k::fcr,0u,32u};
    case 72u: case 73u: return s_ps2gdb_slot{k::opaque,slot,32u};
    default: break;
    }
    if (slot<70u)
    {
        return s_ps2gdb_slot{k::fpr,slot-38u,32u};
    }
    if (slot<ps2gdb_register_count)
    {
        // These are saved-structure slots, some explicitly unsaved.
        // Do not replace the earlier COP0 observations with these values.
        return s_ps2gdb_slot{k::cop0_shadow,slot-74u,32u};
    }
    return {};
}

using s_ps2gdb_payload=std::array<std::uint64_t,ps2gdb_register_count>;
enum class e_ps2gdb_payload_error { extent, non_hex };

// Decode only the unframed all-register payload. No checksum, target
// negotiation, register writes, unknown-byte extension or normalization.
// Preserve even noncanonical raw high bits and a nonzero slot zero.
inline std::expected<s_ps2gdb_payload,e_ps2gdb_payload_error>
decode_ps2gdb_payload(std::string_view payload)
{
    using e=e_ps2gdb_payload_error;
    if (payload.size()!=ps2gdb_payload_hex_size)
    {
        return std::unexpected(e::extent);
    }
    s_ps2gdb_payload result{};
    for (std::size_t slot=0u;slot<result.size();++slot)
    {
        for (unsigned byte=0u;byte<8u;++byte)
        {
            const auto begin=payload.data()+slot*ps2gdb_register_hex_size+byte*2u;
            unsigned value{};
            const auto parsed=std::from_chars(begin,begin+2u,value,16);
            if (parsed.ec!=std::errc{} || parsed.ptr!=begin+2u)
            {
                return std::unexpected(e::non_hex);
            }
            result[slot]|=static_cast<std::uint64_t>(value)<<(byte*8u);
        }
    }
    return result;
}
}
