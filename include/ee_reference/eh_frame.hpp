#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace ee_reference::elf
{
enum class e_eh_frame_error
{
    section_limit, record_limit, bad_coordinates, truncated, bad_record,
    unsupported_length, unsupported_version, unsupported_augmentation,
    unsupported_encoding, bad_leb, bad_cie_reference, bad_range
};

struct s_eh_frame_error
{
    e_eh_frame_error code;
    std::size_t section_offset;
};

template<typename t_value>
using t_eh_frame_result = std::expected<t_value, s_eh_frame_error>;

struct s_eh_frame_limits
{
    static constexpr std::size_t max_section_bytes = 16u * 1024u * 1024u;
    static constexpr std::size_t max_records = 100000u;
    std::size_t section_bytes = max_section_bytes;
    std::size_t records = max_records;
};

enum class e_eh_augmentation { none, z_r, z_plr };
// Native-width fields require a separately established four-byte pointer size.
enum class e_eh_pointer_width { known_32, not_established_32 };

struct s_eh_cie
{
    std::size_t record_offset, record_size, instructions_offset, instructions_size;
    std::uint32_t code_alignment;
    std::int32_t data_alignment;
    std::uint8_t return_register, encoding;
    e_eh_augmentation augmentation;
    std::optional<std::uint32_t> raw_personality;
};

struct s_eh_fde
{
    std::size_t record_offset, record_size, cie_offset, location_offset, range_offset;
    std::size_t instructions_offset, instructions_size;
    std::uint32_t raw_cie_pointer, raw_location, raw_range;
    std::uint8_t encoding;
    std::uint32_t start;
    std::uint64_t end;
    std::optional<std::uint32_t> raw_lsda;
};

struct s_eh_frame_observations
{
    std::uint32_t section_address;
    std::uint64_t section_file_offset;
    std::size_t section_size;
    std::vector<s_eh_cie> cies;
    std::vector<s_eh_fde> fdes;
    std::optional<std::size_t> terminator_offset;
    std::size_t uninterpreted_trailing_bytes{};
};

namespace eh_frame_detail
{
constexpr std::uint64_t address_end = 0x100000000ULL;

// This cursor is restricted to one validated record body.
class c_cursor
{
public:
    c_cursor(std::span<const std::uint8_t> bytes, std::size_t base) :
        m_bytes(bytes), m_base(base) {}

    std::size_t offset() const { return m_base + m_position; }
    std::size_t remaining() const { return m_bytes.size() - m_position; }

    t_eh_frame_result<std::uint8_t> byte()
    {
        if (remaining() == 0u)
        {
            return std::unexpected(s_eh_frame_error{e_eh_frame_error::truncated, offset()});
        }
        return m_bytes[m_position++];
    }

    t_eh_frame_result<std::uint32_t> word()
    {
        if (remaining() < 4u)
        {
            return std::unexpected(s_eh_frame_error{e_eh_frame_error::truncated, offset()});
        }
        std::uint32_t value = 0u;
        for (unsigned i = 0u; i < 4u; ++i)
        {
            value |= std::uint32_t{m_bytes[m_position++]} << (8u * i);
        }
        return value;
    }

    t_eh_frame_result<std::int64_t> leb32(bool signed_value)
    {
        const auto begin = offset();
        std::uint64_t value = 0u;
        for (unsigned i = 0u; i < 5u; ++i)
        {
            const auto next = byte();
            if (!next)
            {
                return std::unexpected(next.error());
            }
            value |= std::uint64_t{static_cast<std::uint8_t>(*next & 0x7fu)} << (7u * i);
            if ((*next & 0x80u) == 0u)
            {
                auto decoded = static_cast<std::int64_t>(value);
                if (signed_value && (*next & 0x40u) != 0u)
                {
                    decoded -= std::int64_t{1} << (7u * (i + 1u));
                }
                if ((signed_value && (decoded < std::numeric_limits<std::int32_t>::min() ||
                    decoded > std::numeric_limits<std::int32_t>::max())) ||
                    (!signed_value && decoded > std::numeric_limits<std::uint32_t>::max()))
                {
                    return std::unexpected(s_eh_frame_error{e_eh_frame_error::bad_leb, begin});
                }
                return decoded;
            }
        }
        return std::unexpected(s_eh_frame_error{e_eh_frame_error::bad_leb, begin});
    }

private:
    std::span<const std::uint8_t> m_bytes;
    std::size_t m_base, m_position{};
};

constexpr bool supported_encoding(std::uint8_t encoding)
{
    return encoding == 0x00u || encoding == 0x03u ||
        encoding == 0x0bu || encoding == 0x1bu;
}

inline t_eh_frame_result<s_eh_cie> read_cie(c_cursor& cursor,
    std::size_t record_offset, std::size_t record_size, e_eh_pointer_width pointer_width)
{
    using e = e_eh_frame_error;
    const auto version = cursor.byte();
    if (!version)
    {
        return std::unexpected(version.error());
    }
    if (*version != 1u)
    {
        return std::unexpected(s_eh_frame_error{e::unsupported_version, cursor.offset() - 1u});
    }
    const auto augmentation_offset = cursor.offset();
    char augmentation[4]{};
    std::size_t count = 0u;
    for (;;)
    {
        const auto next = cursor.byte();
        if (!next)
        {
            return std::unexpected(next.error());
        }
        if (*next == 0u)
        {
            break;
        }
        if (count == sizeof(augmentation))
        {
            return std::unexpected(s_eh_frame_error{e::unsupported_augmentation, augmentation_offset});
        }
        augmentation[count++] = static_cast<char>(*next);
    }
    const std::string_view name(augmentation, count);
    s_eh_cie row{};
    row.record_offset = record_offset;
    row.record_size = record_size;
    if (name.empty())
    {
        row.augmentation = e_eh_augmentation::none;
    }
    else if (name == "zR")
    {
        row.augmentation = e_eh_augmentation::z_r;
    }
    else if (name == "zPLR")
    {
        row.augmentation = e_eh_augmentation::z_plr;
    }
    else
    {
        return std::unexpected(s_eh_frame_error{e::unsupported_augmentation, augmentation_offset});
    }

    if (pointer_width != e_eh_pointer_width::known_32 &&
        row.augmentation != e_eh_augmentation::z_r)
    {
        return std::unexpected(s_eh_frame_error{e::unsupported_encoding, augmentation_offset});
    }
    const auto code = cursor.leb32(false);
    if (!code)
    {
        return std::unexpected(code.error());
    }
    const auto data = cursor.leb32(true);
    if (!data)
    {
        return std::unexpected(data.error());
    }
    const auto reg = cursor.byte();
    if (!reg)
    {
        return std::unexpected(reg.error());
    }
    if (*code == 0)
    {
        return std::unexpected(s_eh_frame_error{e::bad_record, record_offset});
    }
    row.code_alignment = static_cast<std::uint32_t>(*code);
    row.data_alignment = static_cast<std::int32_t>(*data);
    row.return_register = *reg;

    if (row.augmentation != e_eh_augmentation::none)
    {
        const auto length_offset = cursor.offset();
        const auto length = cursor.leb32(false);
        if (!length)
        {
            return std::unexpected(length.error());
        }
        const auto wanted = row.augmentation == e_eh_augmentation::z_plr ? 7u : 1u;
        if (static_cast<std::uint64_t>(*length) > cursor.remaining())
        {
            return std::unexpected(s_eh_frame_error{e::truncated, cursor.offset()});
        }
        if (*length != wanted)
        {
            return std::unexpected(s_eh_frame_error{e::unsupported_augmentation, length_offset});
        }
        if (row.augmentation == e_eh_augmentation::z_plr)
        {
            const auto personality_encoding = cursor.byte();
            const auto personality = cursor.word();
            const auto lsda_encoding = cursor.byte();
            // The declared augmentation extent was checked above.
            if (*personality_encoding != 0x80u || *lsda_encoding != 0u)
            {
                return std::unexpected(s_eh_frame_error{e::unsupported_encoding, length_offset});
            }
            row.raw_personality = *personality;
        }
        row.encoding = *cursor.byte();
        if (!supported_encoding(row.encoding) ||
            (row.encoding == 0u && pointer_width != e_eh_pointer_width::known_32))
        {
            return std::unexpected(s_eh_frame_error{e::unsupported_encoding, cursor.offset() - 1u});
        }
    }
    row.instructions_offset = cursor.offset();
    row.instructions_size = cursor.remaining();
    return row;
}

inline t_eh_frame_result<s_eh_fde> read_fde(c_cursor& cursor, const s_eh_cie& cie,
    std::size_t record_offset, std::size_t record_size, std::uint32_t pointer,
    std::uint32_t section_address)
{
    using e = e_eh_frame_error;
    s_eh_fde row{};
    row.record_offset = record_offset;
    row.record_size = record_size;
    row.cie_offset = cie.record_offset;
    row.raw_cie_pointer = pointer;
    row.encoding = cie.encoding;
    row.location_offset = cursor.offset();
    const auto raw_location = cursor.word();
    if (!raw_location)
    {
        return std::unexpected(raw_location.error());
    }
    row.range_offset = cursor.offset();
    const auto raw_range = cursor.word();
    if (!raw_range)
    {
        return std::unexpected(raw_range.error());
    }
    row.raw_location = *raw_location;
    row.raw_range = *raw_range;
    if (cie.augmentation != e_eh_augmentation::none)
    {
        const auto length_offset = cursor.offset();
        const auto length = cursor.leb32(false);
        if (!length)
        {
            return std::unexpected(length.error());
        }
        const auto wanted = cie.augmentation == e_eh_augmentation::z_plr ? 4u : 0u;
        if (static_cast<std::uint64_t>(*length) > cursor.remaining())
        {
            return std::unexpected(s_eh_frame_error{e::truncated, cursor.offset()});
        }
        if (*length != wanted)
        {
            return std::unexpected(s_eh_frame_error{e::unsupported_augmentation, length_offset});
        }
        if (wanted != 0u)
        {
            row.raw_lsda = *cursor.word();
        }
    }

    // Absolute ELF32 locations retain all address bits, including sdata4.
    // Signed formats still require a nonnegative range magnitude.
    const bool signed_range = cie.encoding == 0x0bu || cie.encoding == 0x1bu;
    auto start = static_cast<std::int64_t>(*raw_location);
    if (cie.encoding == 0x1bu)
    {
        const auto displacement = start >= 0x80000000LL ? start - 0x100000000LL : start;
        start = static_cast<std::int64_t>(section_address) +
            static_cast<std::int64_t>(row.location_offset) + displacement;
    }
    if (*raw_location == 0u || start <= 0 || start >= static_cast<std::int64_t>(address_end) ||
        (start % 4) != 0 || *raw_range == 0u || (*raw_range % 4u) != 0u ||
        (signed_range && *raw_range > 0x7fffffffu))
    {
        return std::unexpected(s_eh_frame_error{e::bad_range, row.location_offset});
    }
    row.start = static_cast<std::uint32_t>(start);
    row.end = static_cast<std::uint64_t>(start) + *raw_range;
    if (row.end > address_end)
    {
        return std::unexpected(s_eh_frame_error{e::bad_range, row.range_offset});
    }
    row.instructions_offset = cursor.offset();
    row.instructions_size = cursor.remaining();
    return row;
}
}

// Observations from a caller-selected linked ELF32 section, not an ELF
// loader. CFI instructions and personality/LSDA values are not evaluated.
// All rows remain in record order, including duplicate/overlapping ranges.
inline t_eh_frame_result<s_eh_frame_observations> observe_eh_frame(
    std::span<const std::uint8_t> bytes, std::uint32_t section_address,
    std::uint64_t section_file_offset, s_eh_frame_limits limits = {},
    e_eh_pointer_width pointer_width = e_eh_pointer_width::known_32)
{
    using e = e_eh_frame_error;
    using namespace eh_frame_detail;
    if (bytes.size() > std::min(limits.section_bytes, s_eh_frame_limits::max_section_bytes))
    {
        return std::unexpected(s_eh_frame_error{e::section_limit, 0u});
    }
    if ((section_address % 4u) != 0u ||
        std::uint64_t{section_address} + bytes.size() > address_end ||
        bytes.size() > std::numeric_limits<std::uint64_t>::max() - section_file_offset)
    {
        return std::unexpected(s_eh_frame_error{e::bad_coordinates, 0u});
    }
    s_eh_frame_observations result{};
    result.section_address = section_address;
    result.section_file_offset = section_file_offset;
    result.section_size = bytes.size();
    const auto max_records = std::min(limits.records, s_eh_frame_limits::max_records);
    for (std::size_t offset = 0u; offset < bytes.size();)
    {
        c_cursor prefix(bytes.subspan(offset), offset);
        const auto length = prefix.word();
        if (!length)
        {
            return std::unexpected(length.error());
        }
        if (*length == 0u)
        {
            result.terminator_offset = offset;
            result.uninterpreted_trailing_bytes = prefix.remaining();
            break;
        }
        if (*length >= 0xfffffff0u)
        {
            return std::unexpected(s_eh_frame_error{e::unsupported_length, offset});
        }
        if (*length > prefix.remaining())
        {
            return std::unexpected(s_eh_frame_error{e::truncated, offset});
        }
        if (*length < 4u || (*length % 4u) != 0u)
        {
            return std::unexpected(s_eh_frame_error{e::bad_record, offset});
        }
        if (result.cies.size() + result.fdes.size() >= max_records)
        {
            return std::unexpected(s_eh_frame_error{e::record_limit, offset});
        }
        c_cursor record(bytes.subspan(offset + 4u, *length), offset + 4u);
        const auto pointer = *record.word();
        const auto record_size = std::size_t{*length} + 4u;
        if (pointer == 0u)
        {
            const auto cie = read_cie(record, offset, record_size, pointer_width);
            if (!cie)
            {
                return std::unexpected(cie.error());
            }
            result.cies.push_back(*cie);
        }
        else
        {
            const auto field = offset + 4u;
            if (pointer > field)
            {
                return std::unexpected(s_eh_frame_error{e::bad_cie_reference, field});
            }
            const auto target = field - pointer;
            const auto cie = std::lower_bound(result.cies.begin(), result.cies.end(), target,
                [](const s_eh_cie& row, std::size_t key) { return row.record_offset < key; });
            if (cie == result.cies.end() || cie->record_offset != target)
            {
                return std::unexpected(s_eh_frame_error{e::bad_cie_reference, field});
            }
            const auto fde = read_fde(record, *cie, offset, record_size, pointer, section_address);
            if (!fde)
            {
                return std::unexpected(fde.error());
            }
            result.fdes.push_back(*fde);
        }
        offset += record_size;
    }
    return result;
}
}
