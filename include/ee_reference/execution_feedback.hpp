#pragma once

#include <ee_reference/discovery.hpp>

#include <algorithm>
#include <span>

namespace ee_reference::analysis
{
// The caller establishes the image key and load generation, including
// the exact linked image and normalized guest virtual address space.
struct s_feedback_binding
{
    std::uint64_t image_key, generation;
    const elf::c_file* image;
};

struct s_execution_feedback
{
    std::uint64_t image_key, generation;
    std::uint32_t pc, captured_base;
    std::span<const std::uint8_t> captured_code;
};

enum class e_feedback_status
{
    matched_window, missing_identity, stale_generation, ambiguous_binding,
    invalid_window, mapping_failed, byte_mismatch, work_limit
};

struct s_feedback_match
{
    e_feedback_status status;
    std::optional<e_mapping_error> mapping_error;
    std::optional<std::uint64_t> file_offset;
};

// Match only the supplied code window, not whole-image runtime identity.
// Caller must independently establish residency, capture completeness,
// address-space identity and that the PC was actually observed executing.
// Never promote a match to a function start, owner or CFG edge.
inline s_feedback_match match_execution_feedback(
    std::span<const s_feedback_binding> bindings,const s_execution_feedback& feedback)
{
    using e = e_feedback_status;
    constexpr std::size_t max_bindings = 4096u, max_bytes = 1048576u;
    if (bindings.size()>max_bindings || feedback.captured_code.size()>max_bytes)
    {
        return {e::work_limit,{},{}};
    }
    const auto size = feedback.captured_code.size();
    if (size==0u || size%4u || feedback.captured_base%4u || feedback.pc%4u ||
        std::uint64_t{feedback.captured_base}+size>0x100000000ULL ||
        feedback.pc<feedback.captured_base ||
        std::uint64_t{feedback.pc}+4u>std::uint64_t{feedback.captured_base}+size)
    {
        return {e::invalid_window,{},{}};
    }
    const s_feedback_binding* selected = nullptr;
    bool known_image = false;
    for (const auto& binding : bindings)
    {
        if (binding.image_key!=feedback.image_key)
        {
            continue;
        }
        known_image = true;
        if (binding.generation!=feedback.generation)
        {
            continue;
        }
        if (selected)
        {
            return {e::ambiguous_binding,{},{}};
        }
        selected = &binding;
    }
    if (!selected || !selected->image)
    {
        return {known_image && !selected ? e::stale_generation : e::missing_identity,{},{}};
    }
    const auto mapping = map_executable(*selected->image,feedback.captured_base,
        static_cast<std::uint32_t>(size));
    if (!mapping)
    {
        return {e::mapping_failed,mapping.error(),{}};
    }
    if (!std::ranges::equal(mapping->bytes,feedback.captured_code))
    {
        return {e::byte_mismatch,{},{}};
    }
    return {e::matched_window,{},mapping->file_offset+(feedback.pc-feedback.captured_base)};
}
}
