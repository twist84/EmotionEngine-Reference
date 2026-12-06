#pragma once

#include <ee_reference/ipu_observations.hpp>

#include <algorithm>
#include <optional>
#include <vector>

namespace ee_reference::devices
{
struct s_ipu_fifo_registers
{
    std::uint32_t ctrl, bp, top, top_busy;
};

// Explicit source-model register observation, not physical FIFO
// capacity or timing. Input count includes buffered whole qwords.
constexpr std::optional<s_ipu_fifo_registers> observe_ipu_fifo_registers(
    std::span<const std::uint8_t> input,std::size_t bit,std::size_t output_bytes,
    std::uint32_t ctrl,bool busy,bool starved)
{
    if (input.size() > std::numeric_limits<std::size_t>::max() / 8u)
    {
        return {};
    }
    const auto words = input.size() / 16u;
    const auto remaining_words = words - std::min(words,bit / 128u);
    const auto bp = static_cast<unsigned>(bit % 128u);
    const bool fp = bp != 0u && remaining_words != 0u;
    const auto ifc = starved ? 0u : static_cast<unsigned>(std::min<std::size_t>(8u,words));
    const auto ofc = static_cast<unsigned>(std::min<std::size_t>(8u,output_bytes / 16u));
    const auto available = input.size() * 8u - std::min(bit,input.size() * 8u);
    const auto count = static_cast<unsigned>(std::min<std::size_t>(32u,available));
    std::uint32_t top = 0u;
    if (!busy)
    {
        for (unsigned i = 0u; i < count; ++i)
        {
            const auto index = bit + i;
            top |= std::uint32_t{(input[index / 8u] >> (7u - index % 8u)) & 1u} << (31u - i);
        }
    }
    return s_ipu_fifo_registers{
        (ctrl & ~0x800000ffu) | (busy ? 0x80000000u : 0u) | ifc | (ofc << 4u),
        starved ? 0u : (fp ? 0x10000u : 0u) |
            (static_cast<unsigned>(std::min<std::size_t>(8u,remaining_words - (fp ? 1u : 0u))) << 8u) | bp,
        top,busy || available < 32u ? 0x80000000u : 0u};
}

enum class e_ipu_stream_step { idle, need_data, completed, invalid_state };

struct s_ipu_fixed_state
{
    std::uint32_t result{};
    std::optional<std::array<std::uint32_t,64>> intra, nonintra;
    std::optional<std::array<std::uint32_t,16>> vq;
    unsigned th0{}, th1{};
};

// Bounded fixed-command stream. Matrices are stored in transmitted
// order, not initialized codec tables or zigzag storage. Only explicit
// begin/step retire a command; appending bytes does not run a decoder.
// No physical FIFO, DMA pulling, codec execution or automatic IRQ.
class c_ipu_fixed_stream
{
public:
    explicit c_ipu_fixed_stream(std::size_t max_input_bytes = 4096u)
        : m_limit(max_input_bytes)
    {
    }

    const s_ipu_fixed_state& state() const
    {
        return m_state;
    }

    std::span<const std::uint8_t> input() const
    {
        return m_input;
    }

    std::size_t bit() const
    {
        return m_bit;
    }

    bool busy() const
    {
        return m_command.has_value();
    }

    bool starved() const
    {
        return m_starved;
    }

    bool append(std::span<const std::uint8_t> bytes)
    {
        if (bytes.size() > m_limit - m_input.size() ||
            bytes.size() > std::numeric_limits<std::size_t>::max() / 8u - m_input.size())
        {
            return false;
        }
        const std::vector<std::uint8_t> copy(bytes.begin(),bytes.end());
        m_input.insert(m_input.end(),copy.begin(),copy.end());
        return true;
    }

    bool begin(std::uint32_t command)
    {
        const auto op = command >> 28u;
        if (busy() || (op != 0u && op != 4u && op != 5u && op != 6u && op != 9u))
        {
            return false;
        }
        m_command = command;
        m_starved = false;
        return true;
    }

    e_ipu_stream_step step()
    {
        if (!m_command)
        {
            return e_ipu_stream_step::idle;
        }
        const auto command = *m_command;
        const auto op = command >> 28u;
        if (op == 0u)
        {
            m_input.clear();
            m_bit = command & 127u;
        }
        else if (op == 9u)
        {
            m_state.th0 = command & 511u;
            m_state.th1 = (command >> 16u) & 511u;
        }
        else
        {
            // BCLR can leave an initial offset ahead of the received
            // bytes. Wait without consuming any additional bits.
            if (m_bit > m_input.size() * 8u)
            {
                m_starved = true;
                return e_ipu_stream_step::need_data;
            }
            const auto result = observe_ipu_fixed_input(m_input,m_bit,command);
            if (result.status == e_ipu_input_status::need_data)
            {
                m_starved = true;
                return e_ipu_stream_step::need_data;
            }
            if (result.status != e_ipu_input_status::ready)
            {
                return e_ipu_stream_step::invalid_state;
            }
            if (op == 4u)
            {
                m_state.result = result.values[0];
            }
            else if (op == 5u)
            {
                (result.nonintra_matrix ? m_state.nonintra : m_state.intra) = result.values;
            }
            else
            {
                std::array<std::uint32_t,16> values{};
                std::copy_n(result.values.begin(),values.size(),values.begin());
                m_state.vq = values;
            }
            m_bit = result.next_bit;
            const auto drop = m_bit / 128u * 16u;
            m_input.erase(m_input.begin(),m_input.begin() +
                static_cast<std::vector<std::uint8_t>::difference_type>(drop));
            m_bit -= drop * 8u;
        }
        m_command.reset();
        m_starved = false;
        return e_ipu_stream_step::completed;
    }

private:
    std::size_t m_limit;
    std::vector<std::uint8_t> m_input;
    std::size_t m_bit{};
    std::optional<std::uint32_t> m_command;
    s_ipu_fixed_state m_state;
    bool m_starved{};
};

// Explicit output drain projection: a refused qword does not advance.
// Caller supplies decoder output and acceptance; no synthetic codec
// data, zero-fill readback or DMA completion is inferred.
constexpr std::optional<std::size_t> observe_ipu_output_drain(
    std::size_t output_size,std::size_t offset,bool accepted)
{
    if (offset > output_size || output_size % 16u != 0u || offset % 16u != 0u)
    {
        return {};
    }
    if (accepted && output_size - offset >= 16u)
    {
        offset += 16u;
    }
    else if (accepted)
    {
        return {};
    }
    return offset;
}
}
