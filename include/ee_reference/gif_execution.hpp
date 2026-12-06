#pragma once

#include <ee_reference/device_streams.hpp>

#include <limits>
#include <vector>

namespace ee_reference::devices
{
enum class e_gif_event { tag, primitive, packed, reglist, image, packet_end };
enum class e_gif_boundary { tag, eop };
enum class e_gif_batch_error { invalid_context, invalid_segment, limit, path_conflict, path3_masked };

struct s_gif_path_cursor
{
    std::uint64_t low{}, high{};
    unsigned consumed{};
    bool active{}, packet_open{};
    constexpr bool operator==(const s_gif_path_cursor&) const = default;
};

struct s_gif_context
{
    std::array<s_gif_path_cursor,3> paths{};
    bool path3_masked{};
    constexpr bool operator==(const s_gif_context&) const = default;
};

struct s_gif_segment
{
    unsigned path;
    std::span<const std::uint8_t> bytes;
};

struct s_gif_event
{
    e_gif_event kind;
    unsigned path, descriptor;
    std::size_t byte_offset;
    std::uint64_t low, high;
};

struct s_gif_batch
{
    s_gif_context before, after;
    std::vector<s_gif_event> events;
    std::size_t bytes{};
};

constexpr unsigned gif_logical_items(s_gif_tag tag)
{
    return tag.flg < 2u ? tag.nloop * tag.nreg() : tag.nloop;
}

constexpr bool valid_gif_cursor(const s_gif_path_cursor& cursor)
{
    const auto tag = decode_gif({cursor.low,cursor.high});
    const auto count = gif_logical_items(tag);
    return cursor.active ?
        cursor.packet_open && cursor.consumed < count &&
            (tag.flg != 1u || cursor.consumed % 2u == 0u) :
        cursor.consumed == 0u;
}

// Caller provides the order of PATH1/2/3 segments. The tag-boundary
// candidate reflects the pinned synchronous PATH1/2 interleave gate;
// EOP-boundary is an explicit stricter comparison candidate. Neither
// chooses a winner or models physical arbitration or intermittent
// PATH3 suspension. Masked PATH3 admission is conservatively refused.
inline std::expected<s_gif_batch,e_gif_batch_error> plan_gif_batch(
    s_gif_context context,std::span<const s_gif_segment> segments,
    e_gif_boundary boundary = e_gif_boundary::tag,std::size_t max_qwords = 65536u)
{
    if (boundary != e_gif_boundary::tag && boundary != e_gif_boundary::eop)
    {
        return std::unexpected(e_gif_batch_error::invalid_context);
    }
    unsigned owners = 0u;
    for (const auto& cursor : context.paths)
    {
        if (!valid_gif_cursor(cursor))
        {
            return std::unexpected(e_gif_batch_error::invalid_context);
        }
        owners += (cursor.active ||
            (boundary == e_gif_boundary::eop && cursor.packet_open)) ? 1u : 0u;
    }
    if (owners > 1u)
    {
        return std::unexpected(e_gif_batch_error::invalid_context);
    }
    s_gif_batch plan{context,context,{},0u};
    for (const auto& segment : segments)
    {
        if (segment.path < 1u || segment.path > 3u || segment.bytes.empty() ||
            segment.bytes.size() % 16u != 0u)
        {
            return std::unexpected(e_gif_batch_error::invalid_segment);
        }
        if (segment.bytes.size() / 16u > max_qwords - plan.bytes / 16u ||
            segment.bytes.size() > std::numeric_limits<std::size_t>::max() - plan.bytes)
        {
            return std::unexpected(e_gif_batch_error::limit);
        }
        if (segment.path == 3u && context.path3_masked)
        {
            return std::unexpected(e_gif_batch_error::path3_masked);
        }
        for (unsigned path = 1u; path <= 3u; ++path)
        {
            const auto& other = plan.after.paths[path - 1u];
            if (path != segment.path && (other.active ||
                (boundary == e_gif_boundary::eop && other.packet_open)))
            {
                return std::unexpected(e_gif_batch_error::path_conflict);
            }
        }
        auto& cursor = plan.after.paths[segment.path - 1u];
        for (std::size_t offset = 0u; offset < segment.bytes.size(); offset += 16u)
        {
            const auto low = detail::stream_u64(segment.bytes,offset);
            const auto high = detail::stream_u64(segment.bytes,offset + 8u);
            const auto absolute = plan.bytes + offset;
            const auto emit = [&](e_gif_event kind,unsigned descriptor,
                std::size_t position,std::uint64_t a,std::uint64_t b)
            {
                plan.events.push_back({kind,segment.path,descriptor,position,a,b});
            };
            if (!cursor.active)
            {
                cursor = {low,high,0u,true,true};
                const auto tag = decode_gif({low,high});
                emit(e_gif_event::tag,0u,absolute,low,high);
                if (tag.flg == 0u && tag.pre)
                {
                    emit(e_gif_event::primitive,0u,absolute,tag.prim,0u);
                }
            }
            else
            {
                const auto tag = decode_gif({cursor.low,cursor.high});
                const auto count = gif_logical_items(tag);
                if (tag.flg == 1u)
                {
                    for (unsigned half = 0u; half < 2u && cursor.consumed < count; ++half)
                    {
                        emit(e_gif_event::reglist,*tag.descriptor(cursor.consumed % tag.nreg()),
                            absolute + half * 8u,half == 0u ? low : high,0u);
                        ++cursor.consumed;
                    }
                }
                else
                {
                    const bool packed = tag.flg == 0u;
                    emit(packed ? e_gif_event::packed : e_gif_event::image,
                        packed ? *tag.descriptor(cursor.consumed % tag.nreg()) : 0u,
                        absolute,low,high);
                    ++cursor.consumed;
                }
            }
            const auto tag = decode_gif({cursor.low,cursor.high});
            if (cursor.consumed == gif_logical_items(tag))
            {
                if (tag.eop)
                {
                    emit(e_gif_event::packet_end,0u,absolute,0u,0u);
                }
                cursor = {0u,0u,0u,false,!tag.eop};
            }
        }
        plan.bytes += segment.bytes.size();
    }
    return plan;
}

// Pure observation: rejected or pending batches never publish the
// staged path cursor. GS event effects remain caller-owned.
constexpr std::optional<s_gif_context> project_gif_acceptance(
    const s_gif_batch& plan,s_gif_context current,bool accepted)
{
    if (current != plan.before)
    {
        return {};
    }
    return accepted ? plan.after : current;
}
}
