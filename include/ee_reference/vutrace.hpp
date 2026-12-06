#pragma once

#include <ee_reference/device_streams.hpp>

#include <algorithm>

namespace ee_reference::devices
{
inline constexpr unsigned vutrace_register_count = 67;
inline constexpr unsigned vutrace_memory_size = 16384;
inline constexpr unsigned vutrace_tpc_index = 32 + 26;

enum class e_vutrace_error
{
    header, version, unknown_packet, truncated_packet, register_index,
    memory_range, incomplete_snapshot, bad_pc, missing_push, failed_reader
};

constexpr std::string_view vutrace_error_name(e_vutrace_error error)
{
    switch (error)
    {
    case e_vutrace_error::header: return "invalid VUTR header";
    case e_vutrace_error::version: return "only VUTR version 3 is supported";
    case e_vutrace_error::unknown_packet: return "unknown trace packet";
    case e_vutrace_error::truncated_packet: return "truncated trace packet";
    case e_vutrace_error::register_index: return "invalid register index";
    case e_vutrace_error::memory_range: return "invalid memory patch range";
    case e_vutrace_error::incomplete_snapshot: return "missing initial register, data or code image";
    case e_vutrace_error::bad_pc: return "invalid recorded TPC byte address";
    case e_vutrace_error::missing_push: return "trace does not end in a snapshot";
    case e_vutrace_error::failed_reader: return "reader failed previously";
    }
    return "unknown trace error";
}

struct s_vutrace_error
{
    e_vutrace_error code;
    std::size_t offset;
};

struct s_vutrace_access
{
    std::uint32_t address, size;
};

struct s_vutrace_snapshot
{
    std::array<s_u128, vutrace_register_count> registers{};
    std::array<std::uint8_t, vutrace_memory_size> data{};
    std::array<std::uint8_t, vutrace_memory_size> code{};
    std::optional<s_vutrace_access> load, store;
    std::size_t packet_offset = 0;
    std::size_t index = 0;

    constexpr std::uint32_t pc() const
    {
        return static_cast<std::uint32_t>(registers[vutrace_tpc_index].low);
    }
};

// Streaming reader of the documented VUTR v3 format. The current snapshot
// is valid only after next() returns true, and until the next call.
// No historical snapshot copies or implicit zero initial state are assumed.
class c_vutrace_reader
{
public:
    static std::expected<c_vutrace_reader, s_vutrace_error> open(std::span<const std::uint8_t> bytes)
    {
        if (bytes.size() < 8 || bytes[0] != 'V' || bytes[1] != 'U' ||
            bytes[2] != 'T' || bytes[3] != 'R')
        {
            return std::unexpected(s_vutrace_error{e_vutrace_error::header, 0});
        }
        if (detail::stream_u32(bytes, 4) != 3u)
        {
            return std::unexpected(s_vutrace_error{e_vutrace_error::version, 4});
        }
        return c_vutrace_reader(bytes);
    }

    const s_vutrace_snapshot& snapshot() const { return m_snapshot; }

    std::expected<bool, s_vutrace_error> next()
    {
        if (m_failed)
        {
            return std::unexpected(s_vutrace_error{e_vutrace_error::failed_reader, m_offset});
        }
        m_snapshot.load.reset();
        m_snapshot.store.reset();
        bool pending = false;
        for (; m_offset < m_bytes.size();)
        {
            const auto start = m_offset;
            const auto type = m_bytes[m_offset++];
            std::size_t length = 0;
            switch (type)
            {
            case 'P':
                if (!m_registers || !m_data || !m_code)
                {
                    return fail(e_vutrace_error::incomplete_snapshot, start);
                }
                if (m_snapshot.pc() >= vutrace_memory_size || m_snapshot.pc() % 8u != 0)
                {
                    return fail(e_vutrace_error::bad_pc, start);
                }
                m_snapshot.packet_offset = start;
                m_snapshot.index = m_count++;
                return true;
            case 'R': length = vutrace_register_count * 16u; break;
            case 'I':
            case 'M': length = vutrace_memory_size; break;
            case 'L':
            case 'S': length = 8; break;
            case 'r': length = 17; break;
            case 'm': length = 6; break;
            default: return fail(e_vutrace_error::unknown_packet, start);
            }
            if (length > m_bytes.size() - m_offset)
            {
                return fail(e_vutrace_error::truncated_packet, start);
            }
            const auto payload = m_bytes.subspan(m_offset, length);
            switch (type)
            {
            case 'R':
                for (unsigned i = 0; i < vutrace_register_count; ++i)
                {
                    m_snapshot.registers[i] = read_register(payload, i * 16u);
                }
                m_registers = true;
                break;
            case 'M':
                std::copy(payload.begin(), payload.end(), m_snapshot.data.begin());
                m_data = true;
                break;
            case 'I':
                std::copy(payload.begin(), payload.end(), m_snapshot.code.begin());
                m_code = true;
                break;
            case 'r':
                if (payload[0] >= vutrace_register_count)
                {
                    return fail(e_vutrace_error::register_index, start);
                }
                if (!m_registers)
                {
                    return fail(e_vutrace_error::incomplete_snapshot, start);
                }
                m_snapshot.registers[payload[0]] = read_register(payload, 1);
                break;
            case 'm':
            {
                const unsigned address = unsigned{payload[0]} | (unsigned{payload[1]} << 8);
                if (address > vutrace_memory_size - 4u)
                {
                    return fail(e_vutrace_error::memory_range, start);
                }
                if (!m_data)
                {
                    return fail(e_vutrace_error::incomplete_snapshot, start);
                }
                std::copy(payload.begin() + 2, payload.end(), m_snapshot.data.begin() + address);
                break;
            }
            case 'L':
            case 'S':
            {
                const s_vutrace_access access{detail::stream_u32(payload, 0), detail::stream_u32(payload, 4)};
                (type == 'L' ? m_snapshot.load : m_snapshot.store) = access;
                break;
            }
            default: break;
            }
            pending = true;
            m_offset += length;
        }
        if (pending || m_count == 0)
        {
            return fail(e_vutrace_error::missing_push, m_offset);
        }
        return false;
    }

private:
    explicit c_vutrace_reader(std::span<const std::uint8_t> bytes) : m_bytes(bytes) {}

    static constexpr s_u128 read_register(std::span<const std::uint8_t> bytes, std::size_t offset)
    {
        return {detail::stream_u64(bytes, offset), detail::stream_u64(bytes, offset + 8)};
    }

    std::expected<bool, s_vutrace_error> fail(e_vutrace_error code, std::size_t offset)
    {
        m_failed = true;
        return std::unexpected(s_vutrace_error{code, offset});
    }

    std::span<const std::uint8_t> m_bytes;
    s_vutrace_snapshot m_snapshot{};
    std::size_t m_offset = 8, m_count = 0;
    bool m_registers = false, m_data = false, m_code = false, m_failed = false;
};
}
