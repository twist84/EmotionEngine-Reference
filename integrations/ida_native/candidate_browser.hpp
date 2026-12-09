#pragma once

#include <ee_reference/disassembly.hpp>
#include <ee_reference/entry_audit.hpp>

#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace ee_ida
{
namespace ee = ee_reference;
namespace analysis = ee_reference::analysis;

inline constexpr std::size_t max_file_bytes = 64u * 1024u * 1024u;
inline constexpr std::size_t max_candidates = 100000u;

enum class e_scan_error { invalid_size, invalid_elf, not_executable, work_limit };

struct s_candidate
{
    analysis::s_entry_audit_record evidence;
    std::string instruction;
    std::string selector;
};

struct s_scan
{
    std::vector<s_candidate> rows;
    std::size_t retained = 0, withheld = 0, conflicts = 0;
};

inline std::expected<s_scan, e_scan_error> scan(std::span<const std::uint8_t> bytes)
{
    if (bytes.empty() || bytes.size() > max_file_bytes)
    {
        return std::unexpected(e_scan_error::invalid_size);
    }
    const auto file = ee::elf::c_file::open(bytes);
    if (!file)
    {
        return std::unexpected(e_scan_error::invalid_elf);
    }
    if (file->header().kind() != ee::elf::e_file_kind::executable)
    {
        return std::unexpected(e_scan_error::not_executable);
    }
    analysis::s_discovery_limits limits{};
    limits.entries = max_candidates;
    const auto audit = analysis::audit_entry_candidates(
        *file, limits, analysis::e_pointer_scan_policy::include_mixed_wax);
    if (!audit)
    {
        return std::unexpected(e_scan_error::work_limit);
    }
    s_scan result{};
    result.retained = audit->retained;
    result.withheld = audit->withheld;
    result.conflicts = audit->conflicts;
    result.rows.reserve(audit->records.size());
    for (const auto& record : audit->records)
    {
        s_candidate row{record, {}, {}};
        if (record.first_word)
        {
            const auto decoded = ee::decode_ee(*record.first_word);
            row.instruction = ee::disassemble(decoded, {record.address}).text;
            row.selector = ee::selector_status_name(decoded.status);
        }
        result.rows.push_back(std::move(row));
    }
    return result;
}

// The caller supplies the loader's bidirectional mapping and immutable IDB
// bytes. This establishes only a matching mapped word, not whole-file identity.
template<typename t_to_ea, typename t_to_offset, typename t_read>
std::optional<std::uint64_t> mapped_word(
    const s_candidate& candidate, t_to_ea to_ea, t_to_offset to_offset, t_read read)
{
    const auto& evidence = candidate.evidence;
    if (!evidence.file_offset || !evidence.first_word)
    {
        return std::nullopt;
    }
    const auto offset = *evidence.file_offset;
    if (offset > UINT64_MAX - 3u)
    {
        return std::nullopt;
    }
    const auto ea = to_ea(offset);
    if (!ea || *ea > UINT64_MAX - 3u || (*ea & 3u) != 0u)
    {
        return std::nullopt;
    }
    for (unsigned i = 0; i < 4u; ++i)
    {
        const auto address = *ea + i;
        const auto mapped = to_ea(offset + i);
        const auto inverse = to_offset(address);
        const auto byte = read(address);
        const auto expected = static_cast<std::uint8_t>(*evidence.first_word >> (8u * i));
        if (!mapped || *mapped != address || !inverse || *inverse != offset + i ||
            !byte || *byte != expected)
        {
            return std::nullopt;
        }
    }
    return ea;
}
}
