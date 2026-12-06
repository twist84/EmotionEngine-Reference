#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>

namespace ee_reference::devices
{
enum class e_ipu_input_status { ready, need_data, unsupported, invalid_offset };

struct s_ipu_fixed_input
{
    e_ipu_input_status status;
    std::size_t next_bit;
    unsigned value_count;
    std::array<std::uint32_t, 64> values{};
    bool nonintra_matrix;
};

// A bounded MSB-first observation of contiguous input only. Unlike the
// runtime, there is no FIFO pulling, compaction, matrix permutation or DMA.
constexpr s_ipu_fixed_input observe_ipu_fixed_input(std::span<const std::uint8_t> bytes,
    std::size_t bit, std::uint32_t command)
{
    s_ipu_fixed_input result{e_ipu_input_status::unsupported, bit, 0, {}, false};
    const auto selector = command >> 28u;
    if (selector != 4u && selector != 5u && selector != 6u)
    {
        return result;
    }
    if (bytes.size() > std::numeric_limits<std::size_t>::max() / 8u || bit > bytes.size() * 8u)
    {
        result.status = e_ipu_input_status::invalid_offset;
        return result;
    }
    const unsigned skip = command & 63u;
    const unsigned count = selector == 4u ? 1u : selector == 5u ? 64u : 16u;
    const unsigned width = selector == 4u ? 32u : selector == 5u ? 8u : 16u;
    if (bytes.size() * 8u - bit < skip + count * width)
    {
        result.status = e_ipu_input_status::need_data;
        return result;
    }
    std::size_t cursor = bit + skip;
    for (unsigned i = 0; i < count; ++i)
    {
        std::uint32_t value = 0;
        for (unsigned j = 0; j < width; ++j, ++cursor)
        {
            value = (value << 1u) | ((bytes[cursor / 8u] >> (7u - cursor % 8u)) & 1u);
        }
        result.values[i] = value;
    }
    result.status = e_ipu_input_status::ready;
    result.value_count = count;
    result.next_bit = selector == 4u ? bit + skip : cursor;
    result.nonintra_matrix = selector == 5u && (command & 0x08000000u) != 0;
    return result;
}

// This is the observed completion gate after a command step and drain,
// not an IPU scheduler or an assertion about hardware interrupt timing.
struct s_ipu_completion
{
    bool busy, raise_interrupt;
};

constexpr s_ipu_completion observe_ipu_completion(bool busy, bool decoding,
    bool output_empty, bool interrupt_requested)
{
    const bool finished = busy && !decoding && output_empty;
    return {busy && !finished, finished && interrupt_requested};
}
}
