#pragma once

#include <ee_reference/elf.hpp>

#include <array>
#include <vector>

namespace ee_reference::elf
{
enum class e_erx_range_status
{
    absent, inconsistent_sentinel, empty, overflow, no_named_section,
    ambiguous_section, inconsistent_section, non_file_backed, section_match
};

constexpr std::string_view erx_range_status_name(e_erx_range_status status)
{
    switch (status)
    {
    case e_erx_range_status::absent: return "absent";
    case e_erx_range_status::inconsistent_sentinel: return "inconsistent_sentinel";
    case e_erx_range_status::empty: return "empty";
    case e_erx_range_status::overflow: return "overflow";
    case e_erx_range_status::no_named_section: return "no_named_section";
    case e_erx_range_status::ambiguous_section: return "ambiguous_section";
    case e_erx_range_status::inconsistent_section: return "inconsistent_section";
    case e_erx_range_status::non_file_backed: return "non_file_backed";
    case e_erx_range_status::section_match: return "section_match";
    }
    return "unknown";
}

struct s_erx_range
{
    std::uint32_t address, size;
    e_erx_range_status status;
    std::optional<std::size_t> section;
    std::optional<std::uint32_t> file_offset;
};

// Match the generator's named section address/size fields, not a
// runtime load address or an interpretation of library records.
inline t_result<s_erx_range> observe_erx_range_with_lookup(const c_file& file,
    std::string_view name, std::uint32_t address, std::uint32_t size, c_name_lookup& names)
{
    s_erx_range result{address, size, e_erx_range_status::no_named_section, {}, {}};
    if (address == 0xffffffffu)
    {
        result.status = size == 0 ? e_erx_range_status::absent : e_erx_range_status::inconsistent_sentinel;
        return result;
    }
    if (size == 0)
    {
        result.status = e_erx_range_status::empty;
        return result;
    }
    if (std::uint64_t{address} + size > 0x100000000ULL)
    {
        result.status = e_erx_range_status::overflow;
        return result;
    }
    for (std::size_t i = 1; i < file.header().shnum; ++i)
    {
        const auto section_name = file.section_name_with_lookup(i, names);
        if (!section_name)
        {
            return std::unexpected(section_name.error());
        }
        const auto equal = names.equal(*section_name, name);
        if (!equal)
        {
            return std::unexpected(s_error{equal.error().code, i});
        }
        if (!*equal)
        {
            continue;
        }
        if (result.section)
        {
            result.section.reset();
            result.status = e_erx_range_status::ambiguous_section;
            return result;
        }
        result.section = i;
    }
    if (result.section)
    {
        const auto section = *file.section(*result.section);
        if (section.addr != address || section.size != size)
        {
            result.status = e_erx_range_status::inconsistent_section;
        }
        else if (!file.section_bytes(*result.section))
        {
            result.status = e_erx_range_status::non_file_backed;
        }
        else
        {
            result.status = e_erx_range_status::section_match;
            result.file_offset = section.offset;
        }
    }
    return result;
}

inline t_result<s_erx_range> observe_erx_range(const c_file& file,
    std::string_view name, std::uint32_t address, std::uint32_t size)
{
    c_name_lookup names;
    return observe_erx_range_with_lookup(file, name, address, size, names);
}

struct s_erx_ranges
{
    s_erx_range library, stub;
};

inline t_result<s_erx_ranges> inspect_erx_ranges(const c_file& file, bool program, std::size_t index)
{
    const auto kind = file.header().kind();
    if (kind != e_file_kind::erx && kind != e_file_kind::erx_v2)
    {
        return std::unexpected(s_error{e_error::bad_metadata, index});
    }
    const auto p = program ? file.program(index) : std::nullopt;
    const auto s = program ? std::nullopt : file.section(index);
    if ((program && (!p || p->type != sony_ee_module)) ||
        (!program && (!s || s->type != sony_ee_module)))
    {
        return std::unexpected(s_error{e_error::bad_metadata, index});
    }
    const auto bytes = program ? file.program_bytes(index) : file.section_bytes(index);
    if (!bytes)
    {
        return std::unexpected(s_error{e_error::bad_metadata, index});
    }
    const auto module = parse_module(*bytes, true);
    if (!module)
    {
        return std::unexpected(module.error());
    }
    c_name_lookup names;
    const auto library = observe_erx_range_with_lookup(file, ".erx.lib", module->erx_lib_addr,
        module->erx_lib_size, names);
    if (!library)
    {
        return std::unexpected(library.error());
    }
    const auto stub = observe_erx_range_with_lookup(file, ".erx.stub", module->erx_stub_addr,
        module->erx_stub_size, names);
    if (!stub)
    {
        return std::unexpected(stub.error());
    }
    return s_erx_ranges{*library, *stub};
}
// Scoped ERX record candidates based on a pinned third-party game
// prelinker. Callers select an explicit record start/range; no section
// scanning, pointer resolution, relocation or library binding occurs.
enum class e_erx_record_kind { library, stub };

struct s_erx_record_header
{
    e_erx_record_kind kind;
    std::array<std::uint32_t, 8> raw;
    constexpr std::uint32_t name_address() const { return raw[4]; }
    constexpr std::uint32_t version_raw() const { return raw[5]; }
    constexpr unsigned version_candidate() const { return raw[5] & 0xffffu; }
};

constexpr bool erx_marker(std::span<const std::uint8_t> bytes, std::string_view marker)
{
    if (bytes.size() < marker.size())
    {
        return false;
    }
    for (std::size_t i = 0; i < marker.size(); ++i)
    {
        if (bytes[i] != static_cast<std::uint8_t>(marker[i]))
        {
            return false;
        }
    }
    return true;
}

constexpr std::optional<s_erx_record_header> observe_erx_record_header(
    std::span<const std::uint8_t> bytes)
{
    if (bytes.size() < 32u)
    {
        return {};
    }
    const bool library = erx_marker(bytes, "eRxLiB");
    const bool stub = erx_marker(bytes, std::string_view("ErXsTuB\0", 8));
    if (!library && !stub)
    {
        return {};
    }
    s_erx_record_header result{library ? e_erx_record_kind::library : e_erx_record_kind::stub, {}};
    for (std::size_t i = 0; i < result.raw.size(); ++i)
    {
        result.raw[i] = detail::u32(bytes, i * 4u);
    }
    return result;
}

struct s_erx_stub_range
{
    std::uint32_t begin, end;
    std::uint32_t slot_count;
};

// Raw address space is supplied by the caller; this does not map bytes.
constexpr std::optional<s_erx_stub_range> observe_erx_stub_range(const s_erx_record_header& header)
{
    if (header.kind != e_erx_record_kind::stub || header.raw[7] < header.raw[6] ||
        header.raw[6] % 4u != 0 || (header.raw[7] - header.raw[6]) % 8u != 0)
    {
        return {};
    }
    return s_erx_stub_range{header.raw[6], header.raw[7], (header.raw[7] - header.raw[6]) / 8u};
}

enum class e_erx_stub_slot { padding, ordinal_candidate, unknown };

struct s_erx_stub_slot
{
    e_erx_stub_slot kind;
    std::uint32_t first, second;
    std::optional<unsigned> ordinal;
};

constexpr s_erx_stub_slot observe_erx_stub_slot(std::uint32_t first, std::uint32_t second)
{
    if (first == 0 && second == 0)
    {
        return {e_erx_stub_slot::padding, first, second, {}};
    }
    // Require exact zero-register ADDIU, not just the opcode.
    if (first == 0x0000004du && (second & 0xffff0000u) == 0x24000000u)
    {
        return {e_erx_stub_slot::ordinal_candidate, first, second, second & 0xffffu};
    }
    return {e_erx_stub_slot::unknown, first, second, {}};
}

enum class e_erx_library_stop { sentinel, next_marker, range_end, truncated, word_limit };

struct s_erx_library_words
{
    s_erx_record_header header;
    std::vector<std::uint32_t> words;
    e_erx_library_stop stop;
    std::size_t next_offset;
};

// Preserve raw word positions, including zeros and possible lifecycle
// entries. End-of-range is not proof of a properly terminated record.
inline std::optional<s_erx_library_words> observe_erx_library_words(
    std::span<const std::uint8_t> bytes, std::size_t max_words = 4096)
{
    const auto header = observe_erx_record_header(bytes);
    if (!header || header->kind != e_erx_record_kind::library)
    {
        return {};
    }
    s_erx_library_words result{*header, {}, e_erx_library_stop::range_end, 32u};
    for (; result.next_offset < bytes.size(); result.next_offset += 4u)
    {
        const auto remaining = bytes.subspan(result.next_offset);
        if (erx_marker(remaining, "eRxLiB"))
        {
            result.stop = remaining.size() >= 32u ? e_erx_library_stop::next_marker :
                e_erx_library_stop::truncated;
            break;
        }
        if (remaining.size() < 4u)
        {
            result.stop = e_erx_library_stop::truncated;
            break;
        }
        const auto word = detail::u32(remaining, 0);
        if (word == 0xffffffffu)
        {
            result.stop = e_erx_library_stop::sentinel;
            result.next_offset += 4u;
            break;
        }
        if (result.words.size() == max_words)
        {
            result.stop = e_erx_library_stop::word_limit;
            break;
        }
        result.words.push_back(word);
    }
    return result;
}
// The caller selects a file-backed address range in the same raw
// coordinate space as the record. No base relocation or ELF lookup.
struct s_erx_address_window
{
    std::uint32_t address;
    std::span<const std::uint8_t> bytes;
};

constexpr std::optional<std::span<const std::uint8_t>> erx_window_bytes(
    s_erx_address_window window, std::uint32_t address, std::uint64_t size)
{
    constexpr std::uint64_t limit = 0x100000000ULL;
    if (window.bytes.size() > limit - window.address || address < window.address ||
        !detail::fits(window.bytes, address - window.address, size))
    {
        return {};
    }
    return window.bytes.subspan(address - window.address, static_cast<std::size_t>(size));
}

// Preserve arbitrary name bytes; require a nonempty terminated name
// within both the caller's window and an explicit inspection limit.
inline std::optional<std::string_view> observe_erx_name(const s_erx_record_header& header,
    s_erx_address_window window, std::size_t max_bytes = 256)
{
    const auto first = erx_window_bytes(window, header.name_address(), 1);
    if (!first)
    {
        return {};
    }
    const auto tail = window.bytes.subspan(header.name_address() - window.address);
    const auto bounded = tail.first(max_bytes < tail.size() ? max_bytes : tail.size());
    const auto name = detail::string_at(bounded, 0);
    return name && !name->empty() ? name : std::nullopt;
}

struct s_erx_addressed_slot
{
    std::uint32_t address;
    s_erx_stub_slot slot;
};

// Include padding and unknown slots, with their original addresses.
// Reject partial ranges rather than silently scanning a prefix.
inline std::optional<std::vector<s_erx_addressed_slot>> observe_erx_stub_slots(
    const s_erx_record_header& header, s_erx_address_window window,
    std::size_t max_slots = 4096)
{
    const auto range = observe_erx_stub_range(header);
    if (!range || range->slot_count > max_slots)
    {
        return {};
    }
    const auto bytes = erx_window_bytes(window, range->begin, range->end - range->begin);
    if (!bytes)
    {
        return {};
    }
    std::vector<s_erx_addressed_slot> result;
    result.reserve(range->slot_count);
    for (std::size_t i = 0; i < range->slot_count; ++i)
    {
        const auto offset = i * 8u;
        result.push_back({range->begin + static_cast<std::uint32_t>(offset),
            observe_erx_stub_slot(detail::u32(*bytes, offset), detail::u32(*bytes, offset + 4u))});
    }
    return result;
}

// Caller-owned, already resolved record observations in explicit
// coordinate spaces. Provider identity is opaque; no active-module
// selection, relocation, address adjustment or ownership is inferred.
struct s_erx_export_view
{
    std::uint64_t provider;
    std::uint32_t record_address;
    std::string_view name;
    std::uint32_t version_raw;
    std::span<const std::uint32_t> words;
    e_erx_library_stop stop;
};

enum class e_erx_binding_status { observed_word, ordinal_outside_record, incomplete_record };

struct s_erx_binding_candidate
{
    std::size_t provider_index;
    std::uint64_t provider;
    std::uint32_t record_address, version_raw;
    bool low_version_equal;
    e_erx_binding_status status;
    std::optional<std::uint32_t> raw_word;
};

struct s_erx_binding_observation
{
    std::uint32_t slot_address, import_version_raw;
    unsigned ordinal;
    std::vector<s_erx_binding_candidate> candidates;
};

// Source-observed ordinal indexing counts every export word, including
// lifecycle positions and zeros. Retain every byte-exact name match
// regardless of version: compatibility rules and module selection are
// unknown. A raw word is never declared to be an executable target.
inline std::optional<s_erx_binding_observation> observe_erx_binding_candidates(
    const s_erx_record_header& stub, std::string_view name,
    const s_erx_addressed_slot& slot, std::span<const s_erx_export_view> providers,
    std::size_t max_providers = 4096)
{
    const auto range = observe_erx_stub_range(stub);
    const auto raw = observe_erx_stub_slot(slot.slot.first,slot.slot.second);
    if (!range || name.empty() || name.find('\0') != std::string_view::npos ||
        providers.size() > max_providers || slot.address < range->begin ||
        slot.address >= range->end || (slot.address - range->begin) % 8u != 0 ||
        raw.kind != e_erx_stub_slot::ordinal_candidate || raw.kind != slot.slot.kind ||
        raw.ordinal != slot.slot.ordinal || !raw.ordinal)
    {
        return {};
    }
    s_erx_binding_observation result{slot.address,stub.version_raw(),*raw.ordinal,{}};
    for (std::size_t i = 0; i < providers.size(); ++i)
    {
        const auto& source = providers[i];
        if (source.name.empty() || source.name.find('\0') != std::string_view::npos)
        {
            return {};
        }
        if (source.name != name)
        {
            continue;
        }
        const bool complete = source.stop == e_erx_library_stop::sentinel ||
            source.stop == e_erx_library_stop::next_marker;
        const bool present = result.ordinal < source.words.size();
        const auto status = !complete ? e_erx_binding_status::incomplete_record :
            present ? e_erx_binding_status::observed_word :
            e_erx_binding_status::ordinal_outside_record;
        result.candidates.push_back({i,source.provider,source.record_address,source.version_raw,
            (source.version_raw & 0xffffu) == stub.version_candidate(),status,
            present ? std::optional<std::uint32_t>{source.words[result.ordinal]} : std::nullopt});
    }
    return result;
}
}
