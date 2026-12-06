#include <ee_reference/ipu_observations.hpp>
#include <ee_reference/sif_observations.hpp>

namespace d = ee_reference::devices;

constexpr std::array<std::uint8_t, 5> input{0x12, 0x34, 0x56, 0x78, 0x9a};
constexpr auto peek = d::observe_ipu_fixed_input(input, 1, 0x40000003u);
static_assert(peek.status == d::e_ipu_input_status::ready && peek.next_bit == 4);
static_assert(peek.values[0] == 0x23456789u && peek.value_count == 1);
constexpr auto starved = d::observe_ipu_fixed_input(input, 1, 0x40000008u);
static_assert(starved.status == d::e_ipu_input_status::need_data &&
    starved.next_bit == 1 && starved.value_count == 0);
static_assert(d::observe_ipu_fixed_input(input, 41, 0x40000000u).status ==
    d::e_ipu_input_status::invalid_offset);
static_assert(d::observe_ipu_fixed_input(input, 0, 0x80000000u).status ==
    d::e_ipu_input_status::unsupported);
static_assert(d::observe_ipu_completion(true, true, true, true).busy);
static_assert(d::observe_ipu_completion(true, false, false, true).busy);
static_assert(d::observe_ipu_completion(true, false, true, true).raise_interrupt);
static_assert(!d::observe_ipu_completion(false, false, true, true).raise_interrupt);

int main()
{
    std::array<std::uint8_t, 65> bytes{};
    for (unsigned i = 0; i < bytes.size(); ++i)
    {
        bytes[i] = static_cast<std::uint8_t>(i);
    }
    const auto iq = d::observe_ipu_fixed_input(bytes, 0, 0x58000008u);
    if (iq.status != d::e_ipu_input_status::ready || iq.next_bit != 520 ||
        iq.value_count != 64 || !iq.nonintra_matrix || iq.values[0] != 1 || iq.values[63] != 64)
    {
        return 1;
    }
    const auto vq = d::observe_ipu_fixed_input(bytes, 0, 0x60000008u);
    if (vq.status != d::e_ipu_input_status::ready || vq.value_count != 16 ||
        vq.next_bit != 264 || vq.values[0] != 0x0102 || vq.values[15] != 0x1f20)
    {
        return 2;
    }
    for (unsigned size = 0; size < 65; ++size)
    {
        const auto short_iq = d::observe_ipu_fixed_input(std::span(bytes).first(size), 0, 0x50000008u);
        if (short_iq.status != d::e_ipu_input_status::need_data || short_iq.next_bit != 0 ||
            short_iq.value_count != 0)
        {
            return 3;
        }
    }
    using side = d::e_sif_side;
    d::s_sif_mailboxes initial{1, 2, 0x55, 0xaa, {3, 4, 5}};
    const auto rejected = d::observe_sif_write(initial, side::ee, 2, 0);
    const auto rejected_iop = d::observe_sif_write(initial, side::iop, 1, 0);
    if (rejected.accepted || rejected.state.smcom != 2 || rejected_iop.accepted ||
        rejected_iop.state.mscom != 1)
    {
        return 4;
    }
    auto state = d::observe_sif_write(initial, side::ee, 3, 0x80).state;
    state = d::observe_sif_write(state, side::iop, 3, 0x05).state;
    state = d::observe_sif_write(state, side::iop, 4, 0x01).state;
    state = d::observe_sif_write(state, side::ee, 4, 0x20).state;
    if (state.msflag != 0xd0 || state.smflag != 0x8b)
    {
        return 5;
    }
    state = d::observe_sif_write(state, side::ee, 0x80000001u, 9).state;
    if (d::observe_sif_write(state, side::iop, 0x80000001u, 0).accepted)
    {
        return 6;
    }
    state = d::observe_sif_reboot(state);
    if (state.mscom != 1 || state.smcom || state.msflag || state.smflag ||
        state.software != std::array<std::uint32_t, 3>{3, 9, 0})
    {
        return 7;
    }
    return 0;
}
