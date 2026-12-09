#pragma once

#include "reconstruction_snapshot.hpp"

namespace ee_ida
{
inline constexpr std::size_t max_frame_inventory_rows = 65536;

struct s_frame_member_observation
{
    std::uint64_t offset_bits = 0, size_bits = 0;
    std::uint32_t flags = 0;
    std::string name, comment;
    bool gap = false, return_address = false, saved_registers = false;
    bool operator==(const s_frame_member_observation&) const = default;
};

struct s_frame_sp_observation
{
    std::uint64_t ea = 0;
    std::int64_t cumulative_delta = 0;
    bool operator==(const s_frame_sp_observation&) const = default;
};

struct s_frame_regvar_observation
{
    s_idb_range range{};
    std::string canonical, user, comment;
    bool operator==(const s_frame_regvar_observation&) const = default;
};

struct s_frame_label_observation
{
    std::uint64_t ea = 0;
    std::string name;
    bool operator==(const s_frame_label_observation&) const = default;
};

struct s_frame_inventory
{
    std::uint64_t owner = 0, locals = 0, saved = 0, purged_args = 0, frame_pointer_delta = 0;
    std::optional<std::uint64_t> frame_id;
    std::uint64_t total_bytes = 0;
    // Frame offsets in bytes: locals, saved registers, return address, arguments.
    std::array<s_idb_range, 4> parts{};
    std::string frame_type, fields, field_comments;
    std::vector<s_frame_member_observation> members;
    std::vector<s_frame_sp_observation> points;
    std::vector<s_frame_regvar_observation> regvars;
    std::vector<s_frame_label_observation> labels;
    bool operator==(const s_frame_inventory&) const = default;
};

enum class e_frame_inventory_status
{
    observed, invalid_scope, invalid_layout, inconsistent_frame, work_limit
};

inline e_frame_inventory_status validate_frame_inventory(const s_frame_inventory& state,
    const s_owner_coverage& coverage, std::size_t row_limit = max_frame_inventory_rows,
    std::size_t text_limit = max_snapshot_text)
{
    using enum e_frame_inventory_status;
    row_limit = std::min(row_limit, max_frame_inventory_rows);
    text_limit = std::min(text_limit, max_snapshot_text);
    if (coverage.chunks.empty() || coverage.chunks.size() > max_owner_chunks ||
        std::none_of(coverage.chunks.begin(), coverage.chunks.end(), [&](const auto& chunk)
            { return chunk.chunk.entry && chunk.chunk.range.begin == state.owner; }))
    {
        return invalid_scope;
    }
    if (state.members.size() > row_limit || state.points.size() > row_limit - state.members.size() ||
        state.regvars.size() > row_limit - state.members.size() - state.points.size() ||
        state.labels.size() > row_limit - state.members.size() - state.points.size() - state.regvars.size())
    {
        return work_limit;
    }
    const auto charge = [&](const std::string& value)
    {
        if (value.size() > text_limit)
        {
            return false;
        }
        text_limit -= value.size();
        return true;
    };
    if (!charge(state.frame_type) || !charge(state.fields) || !charge(state.field_comments))
    {
        return work_limit;
    }
    if (!state.frame_id)
    {
        if (state.total_bytes != 0 || state.locals != 0 || state.saved != 0 ||
            state.frame_pointer_delta != 0 || !state.members.empty() ||
            !state.frame_type.empty() || !state.fields.empty() || !state.field_comments.empty() ||
            std::any_of(state.parts.begin(), state.parts.end(),
                [](const auto& part) { return part.begin != 0 || part.end != 0; }))
        {
            return inconsistent_frame;
        }
    }
    else
    {
        if (state.frame_type.empty() || state.total_bytes > UINT64_MAX / 8u)
        {
            return inconsistent_frame;
        }
        std::uint64_t previous = 0;
        for (const auto& part : state.parts)
        {
            if (part.begin < previous || part.end < part.begin || part.end > state.total_bytes)
            {
                return invalid_layout;
            }
            previous = part.end;
        }
        for (const auto& member : state.members)
        {
            const auto bits = state.total_bytes * 8u;
            if (member.offset_bits > bits || member.size_bits > bits - member.offset_bits)
            {
                return invalid_layout;
            }
            if (!charge(member.name) || !charge(member.comment))
            {
                return work_limit;
            }
        }
    }
    std::optional<std::uint64_t> previous_point;
    for (const auto& point : state.points)
    {
        // IDA can record a change at the end of a chunk. Do not treat
        // such a point as a mapped instruction or infer its successor.
        const auto found = std::lower_bound(coverage.chunks.begin(), coverage.chunks.end(), point.ea,
            [](const auto& chunk, std::uint64_t ea) { return chunk.chunk.range.end < ea; });
        if (found == coverage.chunks.end() || point.ea < found->chunk.range.begin ||
            (previous_point && point.ea <= *previous_point))
        {
            return invalid_scope;
        }
        previous_point = point.ea;
    }
    for (const auto& regvar : state.regvars)
    {
        if (regvar.range.end <= regvar.range.begin || regvar.canonical.empty() || regvar.user.empty())
        {
            return invalid_scope;
        }
        if (!charge(regvar.canonical) || !charge(regvar.user) || !charge(regvar.comment))
        {
            return work_limit;
        }
        // A register-variable lifetime may span gaps between chunks.
        // Keep its exact bounds, without interpreting it as code coverage.
    }
    std::optional<std::uint64_t> previous_label;
    for (const auto& label : state.labels)
    {
        if (label.name.empty() || !contains_owner_address(coverage, label.ea) ||
            (previous_label && label.ea <= *previous_label))
        {
            return invalid_scope;
        }
        if (!charge(label.name))
        {
            return work_limit;
        }
        previous_label = label.ea;
    }
    return observed;
}
}
