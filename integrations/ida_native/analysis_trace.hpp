#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace ee_ida
{
enum class e_analysis_event : std::size_t
{
    attached, new_file, old_file, may_be_func, function_bounds, is_switch,
    queue_empty, auto_empty, auto_empty_finally, count
};

inline constexpr std::size_t analysis_event_count = static_cast<std::size_t>(e_analysis_event::count);

inline constexpr const char* analysis_event_name(e_analysis_event event)
{
    constexpr std::array<const char*, analysis_event_count> names{
        "attached", "newfile", "oldfile", "may_be_func", "function_bounds",
        "is_switch", "queue_empty", "auto_empty", "auto_empty_finally"};
    const auto index = static_cast<std::size_t>(event);
    return index < names.size() ? names[index] : "unknown";
}

// First observations retain exact order; counters continue after saturation.
// No allocation, addresses, filenames or database mutation in callbacks.
class c_analysis_trace
{
public:
    static constexpr std::size_t capacity = 256;

    void record(e_analysis_event event) noexcept
    {
        const auto index = static_cast<std::size_t>(event);
        if (index >= m_counts.size())
        {
            return;
        }
        increment(m_counts[index]);
        if (m_size < m_events.size())
        {
            m_events[m_size++] = event;
        }
        else
        {
            increment(m_omitted);
        }
    }

    std::size_t size() const noexcept { return m_size; }
    std::uint64_t omitted() const noexcept { return m_omitted; }
    const auto& events() const noexcept { return m_events; }
    const auto& counts() const noexcept { return m_counts; }

private:
    static void increment(std::uint64_t& value) noexcept
    {
        if (value != std::numeric_limits<std::uint64_t>::max())
        {
            ++value;
        }
    }

    std::array<e_analysis_event, capacity> m_events{};
    std::array<std::uint64_t, analysis_event_count> m_counts{};
    std::size_t m_size = 0;
    std::uint64_t m_omitted = 0;
};
}
