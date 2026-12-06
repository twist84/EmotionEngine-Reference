#pragma once

#include <ee_reference/metadata.hpp>

#include <array>
#include <expected>

namespace ee_reference::devices
{
struct s_named_id
{
    std::uint32_t id;
    std::string_view name;
};

struct s_dma_kind
{
    unsigned id;
    std::string_view name, payload, next_tag;
    bool terminal, pinned_vif1_chain_supported;
};

struct s_dma_channel
{
    unsigned id;
    std::string_view name;
    std::uint32_t chcr;
};

struct s_unpack_format
{
    unsigned id;
    std::string_view name;
    unsigned source_bytes;
    std::string_view expansion;
    bool defined_in_peer;
};

struct s_ipu_command
{
    unsigned id;
    std::string_view name;
    bool pinned_runtime_handler;
    std::string_view description;
};

struct s_sif_mailbox
{
    std::string_view name;
    std::uint32_t ee_address, iop_address;
    unsigned syscall_id;
    std::string_view ee_write, iop_write;
};

struct s_timer
{
    unsigned id;
    std::uint32_t base;
    unsigned intc_cause, count_bits;
    bool has_hold;
};

struct s_mmio_policy_field
{
    std::uint32_t mask;
    std::string_view policy;
};

struct s_mmio_policy
{
    std::string_view name;
    std::uint32_t address;
    unsigned width_bytes;
    std::string_view policy;
    std::optional<std::uint32_t> mask;
    std::size_t field_offset, field_count;
    std::string_view notes;
};

namespace detail
{
#include "detail/devices.inc"
}

template<typename t_record, std::size_t t_size>
constexpr const t_record* find_id(const t_record (&records)[t_size], std::uint32_t id)
{
    for (const auto& record : records)
    {
        if (record.id == id)
        {
            return &record;
        }
    }
    return nullptr;
}

constexpr auto all_dma_kinds() { return std::span<const s_dma_kind>(detail::dma_kinds); }
constexpr auto all_dma_channels() { return std::span<const s_dma_channel>(detail::dma_channels); }
constexpr auto all_vif_commands() { return std::span<const s_named_id>(detail::vif_commands); }
constexpr auto all_unpack_formats() { return std::span<const s_unpack_format>(detail::unpack_formats); }
constexpr auto all_gif_formats() { return std::span<const s_named_id>(detail::gif_formats); }
constexpr auto all_ipu_commands() { return std::span<const s_ipu_command>(detail::ipu_commands); }
constexpr auto all_sif_mailboxes() { return std::span<const s_sif_mailbox>(detail::sif_mailboxes); }
constexpr auto all_sif_commands() { return std::span<const s_named_id>(detail::sif_commands); }
constexpr auto all_timers() { return std::span<const s_timer>(detail::timers); }
constexpr auto all_gs_ad() { return std::span<const s_named_id>(detail::gs_ad); }
constexpr auto all_gs_privileged() { return std::span<const s_named_id>(detail::gs_privileged); }
constexpr auto all_gs_pixel_modes() { return std::span<const s_named_id>(detail::gs_pixel_modes); }

constexpr auto all_mmio_policies() { return std::span<const s_mmio_policy>(detail::mmio_policies); }

constexpr const s_mmio_policy* find_mmio_policy(std::uint32_t address)
{
    for (const auto& policy : all_mmio_policies())
    {
        if (policy.address == address)
        {
            return &policy;
        }
    }
    return nullptr;
}

constexpr std::span<const s_mmio_policy_field> mmio_policy_fields(const s_mmio_policy& policy)
{
    const std::span<const s_mmio_policy_field> all = detail::mmio_policy_fields;
    if (policy.field_offset > all.size() || policy.field_count > all.size() - policy.field_offset)
    {
        return {};
    }
    return all.subspan(policy.field_offset, policy.field_count);
}

struct s_dma_tag
{
    s_u128 raw;
    unsigned qwc, pce, id;
    bool irq;
    std::uint32_t address;
    bool spr;

    constexpr const s_dma_kind* kind() const { return find_id(detail::dma_kinds, id); }
};

constexpr s_dma_tag decode_dma_tag(s_u128 raw)
{
    return {raw, static_cast<unsigned>(raw.low & 0xffffu),
        static_cast<unsigned>((raw.low >> 26) & 3u),
        static_cast<unsigned>((raw.low >> 28) & 7u), ((raw.low >> 31) & 1u) != 0,
        static_cast<std::uint32_t>((raw.low >> 32) & 0x7fffffffu), (raw.low >> 63) != 0};
}

enum class e_dma_error { invalid_tag, unaligned, overflow, scratchpad_unmodelled, stack_overflow, invalid_stack };

struct s_dma_stack
{
    std::array<std::uint32_t, 2> addresses{};
    unsigned size = 0;
};

struct s_dma_step
{
    std::uint32_t payload_address;
    std::optional<std::uint32_t> next_tag;
    s_dma_stack stack;
    bool terminal;
    bool stall_control;
};

// Flat source-chain address arithmetic only. No memory access, transfer,
// arbitration, SPR mapping, MFIFO behaviour or terminal TADR publication.
constexpr std::expected<s_dma_step, e_dma_error> dma_source_step(
    s_dma_tag tag, std::uint32_t tadr, s_dma_stack stack = {}, bool tie = false)
{
    if (tag.id > 7 || tag.qwc > 65535 || tag.address > 0x7fffffffu)
    {
        return std::unexpected(e_dma_error::invalid_tag);
    }
    if (stack.size > stack.addresses.size())
    {
        return std::unexpected(e_dma_error::invalid_stack);
    }
    const bool external_payload = tag.id == 0 || tag.id == 3 || tag.id == 4;
    const bool external_next = tag.id == 2 || tag.id == 5;
    if (tag.spr && (external_payload || external_next))
    {
        return std::unexpected(e_dma_error::scratchpad_unmodelled);
    }
    if ((tadr & 15u) != 0 || ((external_payload || external_next) && (tag.address & 15u) != 0))
    {
        return std::unexpected(e_dma_error::unaligned);
    }
    const std::uint64_t inline_address = std::uint64_t{tadr} + 16;
    const std::uint64_t end = inline_address + std::uint64_t{tag.qwc} * 16;
    if (inline_address > 0xffffffffu ||
        (!external_payload && end > 0xffffffffu) ||
        (external_payload && std::uint64_t{tag.address} + std::uint64_t{tag.qwc} * 16 > 0x100000000ULL))
    {
        return std::unexpected(e_dma_error::overflow);
    }
    const auto after = static_cast<std::uint32_t>(end);
    s_dma_step result{external_payload ? tag.address : static_cast<std::uint32_t>(inline_address),
        std::nullopt, stack, tag.id == 0 || tag.id == 7, tag.id == 4};
    switch (tag.id)
    {
    case 0:
    case 3:
    case 4: result.next_tag = static_cast<std::uint32_t>(inline_address); break;
    case 1:
    case 7: result.next_tag = after; break;
    case 2: result.next_tag = tag.address; break;
    case 5:
        if (stack.size == stack.addresses.size())
        {
            return std::unexpected(e_dma_error::stack_overflow);
        }
        result.stack.addresses[result.stack.size++] = after;
        result.next_tag = tag.address;
        break;
    case 6:
        if (result.stack.size != 0)
        {
            result.next_tag = result.stack.addresses[--result.stack.size];
            if ((*result.next_tag & 15u) != 0)
            {
                return std::unexpected(e_dma_error::unaligned);
            }
        }
        else
        {
            result.terminal = true;
        }
        break;
    default: break;
    }
    result.terminal = result.terminal || (tie && tag.irq);
    return result;
}

struct s_vif_code
{
    std::uint32_t raw;
    unsigned command, num, immediate;
    bool irq;

    constexpr bool is_unpack() const { return (command & 0x60u) == 0x60u; }
    constexpr const s_named_id* kind() const { return find_id(detail::vif_commands, command); }
    constexpr const s_unpack_format* unpack() const
    {
        return is_unpack() ? find_id(detail::unpack_formats, command & 15u) : nullptr;
    }
};

constexpr s_vif_code decode_vif(std::uint32_t word)
{
    return {word, (word >> 24) & 0x7fu, (word >> 16) & 0xffu, word & 0xffffu, (word >> 31) != 0};
}

struct s_vif_cycle
{
    unsigned cl, wl; // raw 8-bit values, not expanded counts
};

struct s_vif_payload
{
    unsigned words;
    unsigned consumed_vectors;
};

// Counts from the pinned VIF parser/peer model, excluding the command word.
// UNPACK requires explicit STCYCL state. CL=0 remains literal zero;
// WL=0 and NUM=0 expand to 256 as recorded, not a hardware guarantee.
constexpr std::optional<s_vif_payload> vif_payload(s_vif_code code, std::optional<s_vif_cycle> cycle = {})
{
    if (code.command > 127 || code.num > 255 || code.immediate > 65535)
    {
        return std::nullopt;
    }
    const unsigned num = code.num == 0 ? 256u : code.num;
    if (code.is_unpack())
    {
        const auto* format = code.unpack();
        if (!format || !format->defined_in_peer || !cycle || cycle->cl > 255 || cycle->wl > 255)
        {
            return std::nullopt;
        }
        const unsigned wl = cycle->wl == 0 ? 256u : cycle->wl;
        const unsigned cl = cycle->cl;
        const unsigned tail = num % wl;
        const unsigned consumed = wl <= cl ? num : (num / wl) * cl + (tail < cl ? tail : cl);
        return s_vif_payload{(consumed * format->source_bytes + 3u) / 4u, consumed};
    }
    if (!code.kind())
    {
        return std::nullopt;
    }
    unsigned words = 0;
    switch (code.command)
    {
    case 0x20: words = 1; break;
    case 0x30:
    case 0x31: words = 4; break;
    case 0x4a: words = num * 2; break;
    case 0x50:
    case 0x51: words = (code.immediate == 0 ? 65536u : code.immediate) * 4u; break;
    default: break;
    }
    return s_vif_payload{words, 0};
}

struct s_gif_tag
{
    s_u128 raw;
    unsigned nloop, prim, flg, nreg_raw;
    bool eop, pre;

    constexpr unsigned nreg() const { return nreg_raw == 0 ? 16u : nreg_raw; }
    constexpr const s_named_id* kind() const { return find_id(detail::gif_formats, flg); }
    constexpr std::optional<unsigned> descriptor(unsigned index) const
    {
        if (index >= nreg() || index >= 16)
        {
            return std::nullopt;
        }
        return static_cast<unsigned>((raw.high >> (index * 4u)) & 15u);
    }
};

constexpr s_gif_tag decode_gif(s_u128 raw)
{
    return {raw, static_cast<unsigned>(raw.low & 0x7fffu),
        static_cast<unsigned>((raw.low >> 47) & 0x7ffu),
        static_cast<unsigned>((raw.low >> 58) & 3u),
        static_cast<unsigned>((raw.low >> 60) & 15u),
        ((raw.low >> 15) & 1u) != 0, ((raw.low >> 46) & 1u) != 0};
}

constexpr std::optional<unsigned> gif_payload_qwords(s_gif_tag tag)
{
    if (tag.flg > 3 || tag.nloop > 32767 || tag.nreg_raw > 15)
    {
        return std::nullopt;
    }
    const auto count = tag.nloop * tag.nreg();
    switch (tag.flg)
    {
    case 0: return count;
    case 1: return (count + 1u) / 2u;
    default: return tag.nloop;
    }
}

constexpr const s_ipu_command* decode_ipu(std::uint32_t word)
{
    return find_id(detail::ipu_commands, word >> 28);
}

struct s_sif_header
{
    unsigned psize, dsize;
    std::uint32_t dest, cid, opt;

    constexpr const s_named_id* command() const { return find_id(detail::sif_commands, cid); }
};

constexpr s_sif_header decode_sif_header(std::array<std::uint32_t, 4> words)
{
    return {words[0] & 0xffu, words[0] >> 8, words[1], words[2], words[3]};
}

constexpr const s_timer* find_timer(unsigned index)
{
    return find_id(detail::timers, index);
}

struct s_timer_mode
{
    unsigned clock_source, gate_mode;
    bool enable_gate, gate_source, zero_return, count_enable;
    bool target_irq_enable, overflow_irq_enable, target_flag, overflow_flag;
};

constexpr s_timer_mode decode_timer_mode(std::uint32_t word)
{
    return {word & 3u, (word >> 4) & 3u, (word & 4u) != 0, (word & 8u) != 0,
        (word & 64u) != 0, (word & 128u) != 0, (word & 256u) != 0,
        (word & 512u) != 0, (word & 1024u) != 0, (word & 2048u) != 0};
}

// GS aliases are intentionally retained in all_gs_ad(). Lookup returns
// the first source record, not a claim of a canonical hardware name.
constexpr const s_named_id* find_gs_ad(unsigned id) { return find_id(detail::gs_ad, id); }
constexpr const s_named_id* find_gs_privileged(std::uint32_t address) { return find_id(detail::gs_privileged, address); }
constexpr const s_named_id* find_gs_pixel_mode(unsigned id) { return find_id(detail::gs_pixel_modes, id); }

constexpr const s_register_layout* gs_ad_layout(unsigned id)
{
    const auto* record = find_gs_ad(id);
    if (!record)
    {
        return nullptr;
    }
    auto name = record->name;
    if (name.ends_with("_1") || name.ends_with("_2"))
    {
        name.remove_suffix(2);
    }
    if (name == "prim") { return find_register_layout("hardware/bitfields.json", "gs_prim"); }
    if (name == "rgbaq") { return find_register_layout("hardware/bitfields.json", "gs_rgbaq"); }
    if (name == "tex0") { return find_register_layout("hardware/bitfields.json", "gs_tex0"); }
    if (name == "clamp") { return find_register_layout("hardware/bitfields.json", "gs_clamp"); }
    if (name == "xyz2" || name == "xyz3") { name = "xyz"; }
    if (name == "xyzf2" || name == "xyzf3") { name = "xyzf"; }
    return find_register_layout("hardware/gs-registers.json", name);
}

constexpr const s_register_layout* gs_privileged_layout(std::uint32_t address)
{
    const auto* record = find_gs_privileged(address);
    if (!record)
    {
        return nullptr;
    }
    auto name = record->name;
    if (name == "dispfb1" || name == "dispfb2" || name == "display1" || name == "display2")
    {
        name.remove_suffix(1);
    }
    return find_register_layout("hardware/gs-registers.json", name);
}

constexpr const s_register_layout* ipu_command_layout(std::uint32_t word)
{
    const auto* record = decode_ipu(word);
    if (!record)
    {
        return nullptr;
    }
    auto name = record->name;
    if (name == "csc" || name == "pack")
    {
        name = "csc_pack";
    }
    return find_register_layout("hardware/ipu.json", name);
}
}
