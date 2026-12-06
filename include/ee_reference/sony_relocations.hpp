#pragma once

#include <ee_reference/elf.hpp>

#include <unordered_set>
#include <vector>

namespace ee_reference::elf
{
inline constexpr unsigned sony_mhi16 = 250;
inline constexpr unsigned sony_addend = 251;

// Pinned EE SRX generator DVP_27_S4 field projection only.
// Symbol value is caller supplied; no relocation resolution or application.
constexpr std::uint32_t project_dvp_27_s4(std::uint32_t word, std::uint32_t symbol_value)
{
    constexpr std::uint32_t field = 0x7ffffff0u;
    return (word & ~field) | (((word & field) + symbol_value) & field);
}

enum class e_chain_error { bad_pair, unaligned_address, address_outside_range, cycle, entry_limit };

constexpr std::string_view chain_error_name(e_chain_error error)
{
    switch (error)
    {
    case e_chain_error::bad_pair: return "expected adjacent Sony REL MHI16 and ADDEND";
    case e_chain_error::unaligned_address: return "unaligned chain address";
    case e_chain_error::address_outside_range: return "chain address outside supplied range";
    case e_chain_error::cycle: return "cycle in chain";
    case e_chain_error::entry_limit: return "chain entry limit exceeded";
    }
    return "unknown chain error";
}

struct s_mhi16_pair
{
    std::uint32_t first_address;
    std::uint32_t addend_raw;
};

// This matches the pinned generator's emitted REL records, not all possible
// Sony loader conventions. ADDEND's r_offset carries data, not an address.
constexpr std::expected<s_mhi16_pair, e_chain_error> mhi16_pair(
    const s_relocation& first, const s_relocation& second)
{
    if (first.domain != e_relocation_domain::sony_module ||
        second.domain != e_relocation_domain::sony_module ||
        first.type != sony_mhi16 || second.type != sony_addend ||
        first.explicit_addend || second.explicit_addend)
    {
        return std::unexpected(e_chain_error::bad_pair);
    }
    return s_mhi16_pair{first.offset, second.offset};
}

struct s_mhi16_link
{
    std::uint32_t address;
    std::uint32_t word;
    std::int32_t step_words;
};

struct s_mhi16_chain
{
    s_mhi16_pair pair;
    std::vector<s_mhi16_link> links;
};

// Source-inspected model of the pinned generator output. A single caller-
// selected file-backed address range is required. No instruction or relocation
// is modified, and wrapped addresses or chains crossing this range are rejected.
inline std::expected<s_mhi16_chain, e_chain_error> inspect_mhi16_chain(
    s_mhi16_pair pair, std::uint32_t range_address,
    std::span<const std::uint8_t> bytes, std::size_t max_entries = 4096)
{
    constexpr std::uint64_t address_limit = 0x100000000ULL;
    if (bytes.size() > address_limit - range_address)
    {
        return std::unexpected(e_chain_error::address_outside_range);
    }
    s_mhi16_chain result{pair, {}};
    std::unordered_set<std::uint32_t> seen;
    std::uint32_t address = pair.first_address;
    for (;;)
    {
        if ((address & 3u) != 0)
        {
            return std::unexpected(e_chain_error::unaligned_address);
        }
        if (address < range_address || !detail::fits(bytes, address - range_address, 4))
        {
            return std::unexpected(e_chain_error::address_outside_range);
        }
        if (result.links.size() >= max_entries)
        {
            return std::unexpected(e_chain_error::entry_limit);
        }
        if (!seen.insert(address).second)
        {
            return std::unexpected(e_chain_error::cycle);
        }
        const auto word = detail::u32(bytes, address - range_address);
        const auto low = static_cast<std::int32_t>(word & 0xffffu);
        const auto step = low - ((low & 0x8000) != 0 ? 0x10000 : 0);
        result.links.push_back({address, word, step});
        if (step == 0)
        {
            return result;
        }
        const auto next = static_cast<std::int64_t>(address) + static_cast<std::int64_t>(step) * 4;
        if (next < 0 || next >= static_cast<std::int64_t>(address_limit))
        {
            return std::unexpected(e_chain_error::address_outside_range);
        }
        address = static_cast<std::uint32_t>(next);
    }
}
}
