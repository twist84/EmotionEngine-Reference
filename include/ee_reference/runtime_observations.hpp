#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace ee_reference::devices
{
struct s_qword_progress
{
    std::uint32_t moved_qwc, remaining_qwc, remaining_fifo_words;
};

// Caller-supplied transfer permission and contiguous mapping capacity.
// FIFO capacity is expressed in 32-bit words, not quadwords. This is a
// bounded payload projection only, not a tag, IRQ or completion model.
constexpr s_qword_progress observe_qword_progress(std::uint32_t requested_qwc,
    std::uint32_t available_fifo_words, std::uint32_t mapped_qwc, bool permitted)
{
    const auto moved = permitted ? std::min({requested_qwc, available_fifo_words / 4u, mapped_qwc}) : 0u;
    return {moved, requested_qwc - moved, available_fifo_words - moved * 4u};
}

enum class e_order_violation { none, reflexive, transitivity, equivalence_transitivity };

struct s_order_audit
{
    e_order_violation violation;
    std::size_t a, b, c;
};

// Audit a finite caller-supplied less-than relation, row-major 0/1 bytes.
// Bounded to 64 elements. This does not sort or infer a hardware priority.
// Indices identify a witness only when violation is not none.
constexpr std::optional<s_order_audit> audit_strict_weak_order(
    std::span<const std::uint8_t> relation, std::size_t count)
{
    using e = e_order_violation;
    if (count > 64u || relation.size() != count * count)
    {
        return {};
    }
    for (const auto value : relation)
    {
        if (value > 1u)
        {
            return {};
        }
    }
    const auto less = [&](std::size_t a, std::size_t b)
    {
        return relation[a * count + b] != 0u;
    };
    const auto equivalent = [&](std::size_t a, std::size_t b)
    {
        return !less(a,b) && !less(b,a);
    };
    for (std::size_t a = 0; a < count; ++a)
    {
        if (less(a,a))
        {
            return s_order_audit{e::reflexive,a,a,a};
        }
    }
    for (std::size_t a = 0; a < count; ++a)
    {
        for (std::size_t b = 0; b < count; ++b)
        {
            for (std::size_t c = 0; c < count; ++c)
            {
                if (less(a,b) && less(b,c) && !less(a,c))
                {
                    return s_order_audit{e::transitivity,a,b,c};
                }
                if (equivalent(a,b) && equivalent(b,c) && !equivalent(a,c))
                {
                    return s_order_audit{e::equivalence_transitivity,a,b,c};
                }
            }
        }
    }
    return s_order_audit{e::none,0,0,0};
}
}
