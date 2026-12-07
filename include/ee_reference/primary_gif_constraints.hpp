#pragma once

#include <ee_reference/primary_device_constraints.hpp>

namespace ee_reference::devices
{
// EE-HW v6.0 pp.161-171. These are documented fields, not bus
// width acceptance, undefined-bit readback or hardware timing.
enum class e_specified_gif_register { ctrl, mode, stat, tag0, tag1, tag2, tag3, cnt, p3cnt, p3tag };

struct s_specified_gif_register
{
    std::uint32_t address, documented_mask;
    e_specified_register_access access;
    unsigned printed_page;
    bool requires_pause;
};

constexpr std::optional<s_specified_gif_register> specified_gif_register(e_specified_gif_register reg)
{
    const auto index = static_cast<unsigned>(reg);
    if (index >= 10u)
    {
        return {};
    }
    constexpr unsigned offsets[] = {0u,0x10u,0x20u,0x40u,0x50u,0x60u,0x70u,0x80u,0x90u,0xa0u};
    constexpr std::uint32_t masks[] = {9u,5u,0x1f001fefu,0xffffu,0xffffc000u,
        0xffffffffu,0xffffffffu,0x3fff7fffu,0x7fffu,0xffffu};
    return s_specified_gif_register{0x10003000u + offsets[index],masks[index],
        index < 2u ? e_specified_register_access::write_only : e_specified_register_access::read_only,
        162u + index,index >= 3u};
}

constexpr std::optional<bool> specified_gif_register_access(
    const s_specified_gif_register& reg,bool write,std::optional<bool> paused)
{
    if ((write && reg.access == e_specified_register_access::read_only) ||
        (!write && reg.access == e_specified_register_access::write_only))
    {
        return false;
    }
    return reg.requires_pause ? paused : std::optional<bool>{true};
}

struct s_specified_gif_status
{
    bool register_mask,vif_mask,intermittent,paused,interrupted_path3;
    bool path3_queued,path2_queued,path1_queued,output_active,gs_to_ee;
    unsigned active_path,fifo_qwords;
    bool fifo_count_documented;
    std::uint32_t outside_fields;
};

constexpr s_specified_gif_status specified_gif_status(std::uint32_t word)
{
    const auto count = (word >> 24u) & 31u;
    return {(word & 1u) != 0u,(word & 2u) != 0u,(word & 4u) != 0u,
        (word & 8u) != 0u,(word & 32u) != 0u,(word & 64u) != 0u,
        (word & 128u) != 0u,(word & 256u) != 0u,(word & 512u) != 0u,
        (word & 4096u) != 0u,(word >> 10u) & 3u,count,count <= 16u,
        word & ~0x1f001fefu};
}

// EE-HW pp.149,163. Keep independently sourced masks and defer a
// register-mask set while transmission is active until its end event.
struct s_specified_gif_masks
{
    bool register_mask,vif_mask,register_set_pending;
};

constexpr s_specified_gif_masks specified_gif_register_mask(
    s_specified_gif_masks prior,bool mask,bool transmission_active)
{
    prior.register_set_pending = mask && transmission_active && !prior.register_mask;
    prior.register_mask = mask && (prior.register_mask || !transmission_active);
    return prior;
}

constexpr s_specified_gif_masks specified_gif_vif_mask(s_specified_gif_masks prior,bool mask)
{
    prior.vif_mask = mask;
    return prior;
}

constexpr s_specified_gif_masks specified_gif_transmission_end(s_specified_gif_masks prior)
{
    prior.register_mask |= prior.register_set_pending;
    prior.register_set_pending = false;
    return prior;
}

constexpr bool specified_gif_path3_masked(s_specified_gif_masks masks)
{
    return masks.register_mask || masks.vif_mask;
}

// EE-HW pp.148-149. Caller supplies observed packet/slice boundary
// and requests. No request generation, scheduling or FIFO progression.
enum class e_specified_gif_boundary { packet_end, image_slice_end };
enum class e_specified_gif_path2_request { none, direct, directhl };
struct s_specified_gif_requests
{
    bool path1,path3;
    e_specified_gif_path2_request path2;
};

constexpr std::optional<unsigned> specified_gif_boundary_priority(
    e_specified_gif_boundary boundary,s_specified_gif_requests requests,
    s_specified_gif_masks masks,bool paused,bool intermittent_path3_image)
{
    if (paused)
    {
        return {};
    }
    if (boundary == e_specified_gif_boundary::packet_end)
    {
        return requests.path1 ? 1u :
            requests.path2 != e_specified_gif_path2_request::none ? 2u :
            requests.path3 && !specified_gif_path3_masked(masks) ? 3u : 0u;
    }
    if (boundary != e_specified_gif_boundary::image_slice_end || !intermittent_path3_image)
    {
        return {};
    }
    // A slice does not admit a newly masked PATH3; continuation of the
    // already active transmission is distinct from arbitration to PATH3.
    // Caller identifies this as an active IMAGE slice.
    return requests.path1 ? 1u :
        requests.path2 == e_specified_gif_path2_request::direct ? 2u : 3u;
}

enum class e_specified_xgkick_disposition { immediate_candidate, queued_candidate, stall };

constexpr std::optional<e_specified_xgkick_disposition> specified_gif_xgkick(
    unsigned active_path,bool path1_queued)
{
    using disposition = e_specified_xgkick_disposition;
    if (active_path > 3u)
    {
        return {};
    }
    return active_path == 1u || path1_queued ? disposition::stall :
        active_path == 0u ? disposition::immediate_candidate : disposition::queued_candidate;
}

// EE-HW pp.150-153,159-160. Preserve FLG=3's disabled designation
// separately from its specified image-equivalent payload behavior.
struct s_specified_gif_tag
{
    unsigned flg,nreg,payload_qwords,logical_items;
    bool disabled_format,packet_end,emit_prim,reglist_padding;
    std::uint64_t outside_low_fields;
};

constexpr s_specified_gif_tag specified_gif_tag(s_u128 raw)
{
    const auto tag = decode_gif(raw);
    const auto count = tag.nloop * tag.nreg();
    return {tag.flg,tag.nreg(),tag.flg == 0u ? count : tag.flg == 1u ? (count + 1u) / 2u : tag.nloop,
        tag.flg < 2u ? count : tag.nloop * 2u,tag.flg == 3u,tag.eop,
        tag.nloop != 0u && tag.flg == 0u && tag.pre,tag.flg == 1u && (count & 1u) != 0u,
        raw.low & 0x00003fffffff0000ull};
}

enum class e_specified_gif_descriptor_kind { direct, packed_adc, packed_address, no_output, unspecified };
struct s_specified_gif_descriptor
{
    e_specified_gif_descriptor_kind kind;
    std::optional<unsigned> address;
};

constexpr std::optional<s_specified_gif_descriptor> specified_gif_descriptor(
    unsigned flg,unsigned descriptor)
{
    using kind = e_specified_gif_descriptor_kind;
    if (flg >= 2u || descriptor >= 16u)
    {
        return {};
    }
    if (descriptor == 11u)
    {
        return s_specified_gif_descriptor{kind::unspecified,{}};
    }
    if (descriptor == 15u || (flg == 1u && descriptor == 14u))
    {
        return s_specified_gif_descriptor{kind::no_output,{}};
    }
    if (flg == 0u && descriptor == 14u)
    {
        return s_specified_gif_descriptor{kind::packed_address,{}};
    }
    if (flg == 0u && (descriptor == 4u || descriptor == 5u))
    {
        return s_specified_gif_descriptor{kind::packed_adc,{}};
    }
    return s_specified_gif_descriptor{kind::direct,descriptor};
}

// EE-HW v6.0 pp.153-155. Bit projection only: no floating point
// conversion, GS register side effects, primitive assembly or scheduling.
// The caller owns the Q context and supplies each observed tag boundary.
struct s_specified_gif_q
{
    std::optional<std::uint32_t> bits;
};

constexpr s_specified_gif_q specified_gif_tag_q()
{
    return {0x3f800000u};
}

struct s_specified_gif_packed
{
    e_specified_gif_descriptor_kind kind;
    std::optional<unsigned> address;
    std::uint64_t data, known_fields;
    s_specified_gif_q q_after;
    std::optional<bool> drawing_kick;
    bool parallel_ad_warning;
};

constexpr std::optional<s_specified_gif_packed> specified_gif_packed(
    unsigned descriptor,s_u128 raw,s_specified_gif_q q = {},
    unsigned path = 0u,bool parallel_path1 = false)
{
    const auto info = specified_gif_descriptor(0u,descriptor);
    if (!info || path > 3u)
    {
        return {};
    }
    s_specified_gif_packed result{info->kind,info->address,0u,0u,q,{},false};
    const auto xy = (raw.low & 0xffffull) | ((raw.low >> 16u) & 0xffff0000ull);
    const bool adc = (raw.high & (1ull << 47u)) != 0u;
    const auto fog = (raw.high >> 36u) & 0xffull;
    switch (descriptor)
    {
    case 0u:
        result.data = raw.low & 0x7ffull;
        result.known_fields = 0x7ffull;
        break;
    case 1u:
        result.data = (raw.low & 0xffull) | ((raw.low >> 24u) & 0xff00ull) |
            ((raw.high & 0xffull) << 16u) | ((raw.high >> 8u) & 0xff000000ull);
        result.known_fields = 0xffffffffull;
        if (q.bits)
        {
            result.data |= std::uint64_t{*q.bits} << 32u;
            result.known_fields = 0xffffffffffffffffull;
        }
        break;
    case 2u:
        result.data = raw.low;
        result.known_fields = 0xffffffffffffffffull;
        result.q_after.bits = static_cast<std::uint32_t>(raw.high);
        break;
    case 3u:
        result.data = (raw.low & 0x3fffull) | ((raw.low >> 16u) & 0x3fff0000ull);
        result.known_fields = 0x3fff3fffull;
        break;
    case 4u:
        result.address = adc ? 12u : 4u;
        result.data = xy | (((raw.high >> 4u) & 0xffffffull) << 32u) | (fog << 56u);
        result.known_fields = 0xffffffffffffffffull;
        result.drawing_kick = !adc;
        break;
    case 5u:
        result.address = adc ? 13u : 5u;
        result.data = xy | ((raw.high & 0xffffffffull) << 32u);
        result.known_fields = 0xffffffffffffffffull;
        result.drawing_kick = !adc;
        break;
    case 6u:
    case 7u:
    case 8u:
    case 9u:
    case 12u:
    case 13u:
        result.data = raw.low;
        result.known_fields = 0xffffffffffffffffull;
        break;
    case 10u:
        result.data = fog << 56u;
        result.known_fields = 0xff00000000000000ull;
        break;
    case 14u:
        result.address = static_cast<unsigned>(raw.high & 0xffull);
        result.data = raw.low;
        result.known_fields = 0xffffffffffffffffull;
        result.parallel_ad_warning = path == 3u && parallel_path1;
        break;
    default:
        // Reserved descriptor B and NOP remain distinguishable.
        break;
    }
    return result;
}
}
