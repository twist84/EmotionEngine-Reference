#pragma once

#include <algorithm>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace ee_reference::ps2_boot
{
inline constexpr std::uint64_t block_size = 2048;
inline constexpr std::uint64_t max_directory_bytes = 16 * 1024 * 1024;
inline constexpr std::uint32_t max_records = 65536;
inline constexpr std::uint32_t max_descriptors = 256;
inline constexpr std::size_t max_components = 32;

enum class e_status
{
    resolved, missing_config, missing_declaration, missing_target,
    malformed, ambiguous, unsupported, resource_limit
};

struct s_extent
{
    std::uint64_t record_offset{};
    std::uint32_t extent_lba{};
    std::uint64_t data_lba{};
    std::uint32_t byte_length{};
    std::uint64_t byte_offset() const { return data_lba * block_size; }
};

struct s_declaration
{
    std::uint64_t image_offset{};
    std::size_t config_offset{};
    std::string bytes;
    std::string path;
};

struct s_observation
{
    e_status status{e_status::unsupported};
    std::optional<std::uint64_t> primary_descriptor_offset;
    std::optional<s_extent> config;
    std::optional<s_declaration> declaration;
    std::optional<s_extent> target;
    std::string target_path;
};

namespace detail
{
inline char fold(char c)
{
    return c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
}

inline bool equal(std::string_view a, std::string_view b)
{
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(),
        [](char x, char y) { return fold(x) == fold(y); });
}

inline std::string_view trim(std::string_view s)
{
    constexpr std::string_view whitespace = " \t\r\n";
    const auto first = s.find_first_not_of(whitespace);
    if (first == s.npos)
    {
        return {};
    }
    return s.substr(first, s.find_last_not_of(whitespace) - first + 1);
}

inline bool valid_name(std::string_view name, bool allow_version)
{
    const auto semicolon = name.find(';');
    auto base = name.substr(0, semicolon);
    if (base.empty() || base == "." || base == ".." || trim(base) != base)
    {
        return false;
    }
    for (char c : base)
    {
        if (!((fold(c) >= 'A' && fold(c) <= 'Z') || (c >= '0' && c <= '9') ||
            c == '.' || c == '_' || c == '-' || c == ' '))
        {
            return false;
        }
    }
    if (semicolon != name.npos)
    {
        const auto suffix = name.substr(semicolon + 1);
        if (!allow_version || suffix.empty() || suffix.size() > 5)
        {
            return false;
        }
        unsigned version = 0;
        for (char c : suffix)
        {
            if (c < '0' || c > '9')
            {
                return false;
            }
            version = version * 10 + static_cast<unsigned>(c - '0');
        }
        if (version == 0 || version > 32767)
        {
            return false;
        }
    }
    return true;
}

inline bool matches(std::string_view actual, std::string_view wanted, bool file)
{
    if (!valid_name(actual, file))
    {
        return false;
    }
    if (file && wanted.find(';') == wanted.npos)
    {
        actual = actual.substr(0, actual.find(';'));
    }
    return equal(actual, wanted);
}

inline e_status parse_config(std::string_view config, std::uint64_t offset,
    std::optional<s_declaration>& declaration, std::vector<std::string>& components)
{
    for (std::size_t pos = 0; pos < config.size();)
    {
        const auto newline = config.find('\n', pos);
        const auto end = newline == config.npos ? config.size() : newline + 1;
        const auto raw = config.substr(pos, end - pos);
        const auto line = trim(raw);
        const auto key_end = line.find_first_of("= \t\r\n");
        if (equal(line.substr(0, key_end), "BOOT2"))
        {
            if (declaration)
            {
                return e_status::ambiguous;
            }
            declaration = s_declaration{offset + pos, pos, std::string(raw), {}};
        }
        pos = end;
    }
    if (!declaration)
    {
        return e_status::missing_declaration;
    }
    auto value = trim(trim(declaration->bytes).substr(5));
    if (value.empty() || value.front() != '=')
    {
        return e_status::malformed;
    }
    value = trim(value.substr(1));
    const auto colon = value.find(':');
    if (colon == value.npos)
    {
        return e_status::malformed;
    }
    if (!equal(value.substr(0, colon), "cdrom0"))
    {
        return e_status::unsupported;
    }
    value.remove_prefix(colon + 1);
    if (value.empty() || (value.front() != '/' && value.front() != '\\'))
    {
        return e_status::malformed;
    }
    value.remove_prefix(1);
    for (;;)
    {
        const auto sep = value.find_first_of("/\\");
        const auto component = value.substr(0, sep);
        if (!valid_name(component, sep == value.npos))
        {
            return e_status::malformed;
        }
        if (components.size() >= max_components)
        {
            return e_status::resource_limit;
        }
        components.emplace_back(component);
        declaration->path += '/';
        declaration->path += component;
        if (sep == value.npos)
        {
            break;
        }
        value.remove_prefix(sep + 1);
    }
    return e_status::resolved;
}

inline std::optional<std::uint32_t> both(std::span<const std::uint8_t> b, std::size_t n)
{
    std::uint32_t little = 0, big = 0;
    for (std::size_t i = 0; i < n; ++i)
    {
        little |= std::uint32_t{b[i]} << (8 * i);
        big = (big << 8) | b[n + i];
    }
    if (little != big)
    {
        return std::nullopt;
    }
    return little;
}

struct s_record
{
    s_extent extent;
    std::string_view name;
    bool directory{};
    bool supported{};
};

inline std::optional<s_record> record(std::span<const std::uint8_t> b, std::uint64_t offset)
{
    if (b.size() < 34 || b[0] != b.size() || (b.size() & 1) != 0 || (b[25] & 0x60) != 0)
    {
        return std::nullopt;
    }
    const std::size_t n = b[32];
    const std::size_t padded = 33 + n + (n % 2 == 0 ? 1 : 0);
    if (n == 0 || padded > b.size() || (n % 2 == 0 && b[padded - 1] != 0))
    {
        return std::nullopt;
    }
    const auto lba = both(b.subspan(2), 4);
    const auto length = both(b.subspan(10), 4);
    const auto sequence = both(b.subspan(28), 2);
    if (!lba || !length || !sequence)
    {
        return std::nullopt;
    }
    return s_record{{offset, *lba, std::uint64_t{*lba} + b[1], *length},
        {reinterpret_cast<const char*>(b.data() + 33), n}, (b[25] & 2) != 0,
        *sequence == 1 && (b[25] & 0x8d) == 0 && b[26] == 0 && b[27] == 0 && padded == b.size()};
}

inline std::uint64_t end_lba(const s_extent& e)
{
    return e.data_lba + (std::uint64_t{e.byte_length} + block_size - 1) / block_size;
}

inline bool same_extent(const s_extent& a, const s_extent& b)
{
    return a.extent_lba == b.extent_lba && a.data_lba == b.data_lba && a.byte_length == b.byte_length;
}

class c_reader
{
public:
    explicit c_reader(std::span<const std::uint8_t> image) : m_image(image) {}

    s_observation inspect()
    {
        m_result.status = run();
        return m_result;
    }

private:
    e_status claim(const s_record& r)
    {
        if (!r.supported)
        {
            return e_status::unsupported;
        }
        const auto& e = r.extent;
        if (e.byte_length == 0 || e.extent_lba < m_descriptor_end || end_lba(e) > m_blocks)
        {
            return e_status::malformed;
        }
        for (const auto& prior : m_claimed)
        {
            if (e.extent_lba < end_lba(prior) && prior.extent_lba < end_lba(e))
            {
                return e_status::malformed;
            }
        }
        m_claimed.push_back(e);
        return e_status::resolved;
    }

    e_status lookup(const s_record& dir, const s_record& parent, std::string_view wanted,
        bool file, std::optional<s_record>& found)
    {
        const auto& e = dir.extent;
        if (!dir.directory || e.byte_length % block_size != 0)
        {
            return e_status::malformed;
        }
        if (e.byte_length > max_directory_bytes - m_directory_bytes)
        {
            return e_status::resource_limit;
        }
        m_directory_bytes += e.byte_length;
        unsigned special = 0;
        bool duplicate = false;
        for (std::uint64_t pos = 0; pos < e.byte_length;)
        {
            const auto offset = e.byte_offset() + pos;
            const auto remaining = block_size - pos % block_size;
            const auto b = m_image.subspan(static_cast<std::size_t>(offset), static_cast<std::size_t>(remaining));
            const auto n = b[0];
            if (n == 0)
            {
                if (!std::all_of(b.begin(), b.end(), [](auto v) { return v == 0; }))
                {
                    return e_status::malformed;
                }
                pos += remaining;
                continue;
            }
            if (++m_records > max_records)
            {
                return e_status::resource_limit;
            }
            if (n > remaining)
            {
                return e_status::malformed;
            }
            const auto r = record(b.first(n), offset);
            if (!r)
            {
                return e_status::malformed;
            }
            pos += n;
            if (r->name.size() == 1 && (r->name[0] == 0 || r->name[0] == 1))
            {
                const unsigned expected = r->name[0] == 0 ? 0u : 1u;
                if (special != expected || !r->directory || !r->supported ||
                    !same_extent(r->extent, expected == 0 ? e : parent.extent))
                {
                    return e_status::malformed;
                }
                ++special;
            }
            else
            {
                if (special != 2)
                {
                    return e_status::malformed;
                }
                if (matches(r->name, wanted, file))
                {
                    duplicate = found.has_value();
                    found = r;
                    if (duplicate)
                    {
                        return e_status::ambiguous;
                    }
                }
            }
        }
        if (special != 2)
        {
            return e_status::malformed;
        }
        if (!found)
        {
            return e_status::missing_target;
        }
        return found->directory == file ? e_status::unsupported : e_status::resolved;
    }

    e_status run()
    {
        if (m_image.size() < 17 * block_size)
        {
            return e_status::unsupported;
        }
        std::span<const std::uint8_t> primary;
        for (std::uint64_t lba = 16; lba < 16 + max_descriptors; ++lba)
        {
            const auto offset = lba * block_size;
            if (offset + block_size > m_image.size())
            {
                return e_status::malformed;
            }
            const auto b = m_image.subspan(static_cast<std::size_t>(offset), block_size);
            if (std::string_view(reinterpret_cast<const char*>(b.data() + 1), 5) != "CD001")
            {
                return lba == 16 ? e_status::unsupported : e_status::malformed;
            }
            if (b[6] != 1)
            {
                return e_status::unsupported;
            }
            if (b[0] == 1)
            {
                if (!primary.empty() && !std::equal(primary.begin(), primary.end(), b.begin()))
                {
                    return e_status::ambiguous;
                }
                if (primary.empty())
                {
                    primary = b;
                    m_result.primary_descriptor_offset = offset;
                }
            }
            else if (b[0] == 255)
            {
                m_descriptor_end = lba + 1;
                break;
            }
            else if (b[0] > 3)
            {
                return e_status::unsupported;
            }
        }
        if (m_descriptor_end == 0)
        {
            return e_status::resource_limit;
        }
        if (primary.empty())
        {
            return e_status::unsupported;
        }
        const auto blocks = both(primary.subspan(80), 4);
        const auto set_size = both(primary.subspan(120), 2);
        const auto sequence = both(primary.subspan(124), 2);
        const auto logical_size = both(primary.subspan(128), 2);
        if (!blocks || !set_size || !sequence || !logical_size || *blocks < m_descriptor_end ||
            std::uint64_t{*blocks} * block_size > m_image.size())
        {
            return e_status::malformed;
        }
        if (*set_size != 1 || *sequence != 1 || *logical_size != block_size || primary[881] != 1)
        {
            return e_status::unsupported;
        }
        m_blocks = *blocks;
        const auto root = record(primary.subspan(156, 34), *m_result.primary_descriptor_offset + 156);
        if (!root || !root->directory || root->name.size() != 1 || root->name[0] != 0)
        {
            return e_status::malformed;
        }
        auto status = claim(*root);
        if (status != e_status::resolved)
        {
            return status;
        }
        std::optional<s_record> config;
        status = lookup(*root, *root, "SYSTEM.CNF", true, config);
        if (status != e_status::resolved)
        {
            return status == e_status::missing_target ? e_status::missing_config : status;
        }
        status = claim(*config);
        if (status != e_status::resolved)
        {
            return status;
        }
        m_result.config = config->extent;
        if (config->extent.byte_length > block_size)
        {
            return e_status::resource_limit;
        }
        const auto b = m_image.subspan(static_cast<std::size_t>(config->extent.byte_offset()), config->extent.byte_length);
        std::vector<std::string> components;
        status = parse_config({reinterpret_cast<const char*>(b.data()), b.size()}, config->extent.byte_offset(),
            m_result.declaration, components);
        if (status != e_status::resolved)
        {
            return status;
        }
        auto dir = *root;
        auto parent = *root;
        std::string path;
        for (std::size_t i = 0; i < components.size(); ++i)
        {
            const bool file = i + 1 == components.size();
            std::optional<s_record> found;
            status = lookup(dir, parent, components[i], file, found);
            if (status != e_status::resolved)
            {
                return status;
            }
            status = claim(*found);
            if (status != e_status::resolved)
            {
                return status;
            }
            path += '/';
            path += found->name;
            if (file)
            {
                m_result.target = found->extent;
                m_result.target_path = path;
            }
            parent = dir;
            dir = *found;
        }
        return e_status::resolved;
    }

    std::span<const std::uint8_t> m_image;
    s_observation m_result;
    std::uint64_t m_descriptor_end{};
    std::uint32_t m_blocks{};
    std::uint64_t m_directory_bytes{};
    std::uint32_t m_records{};
    std::vector<s_extent> m_claimed;
};
}

// Path-local observation of one cooked primary ISO tree; not a BIOS or ELF validity claim.
inline s_observation inspect(std::span<const std::uint8_t> image)
{
    return detail::c_reader(image).inspect();
}
}
