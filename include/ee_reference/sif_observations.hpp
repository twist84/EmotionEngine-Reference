#pragma once

#include <array>
#include <cstdint>

namespace ee_reference::devices
{
enum class e_sif_side { ee, iop };

struct s_sif_mailboxes
{
    std::uint32_t mscom{}, smcom{}, msflag{}, smflag{};
    std::array<std::uint32_t, 3> software{};
};

struct s_sif_write_observation
{
    s_sif_mailboxes state;
    bool accepted;
};

// IDs are the normalized mailbox IDs 1..4, not MMIO addresses.
// The three software IDs are accepted only by the EE service path.
constexpr s_sif_write_observation observe_sif_write(s_sif_mailboxes state,
    e_sif_side side, std::uint32_t id, std::uint32_t value)
{
    bool accepted = true;
    const bool ee = side == e_sif_side::ee;
    switch (id)
    {
    case 1:
        if (ee)
        {
            state.mscom = value;
        }
        else
        {
            accepted = false;
        }
        break;
    case 2:
        if (!ee)
        {
            state.smcom = value;
        }
        else
        {
            accepted = false;
        }
        break;
    case 3:
        state.msflag = ee ? state.msflag | value : state.msflag & ~value;
        break;
    case 4:
        state.smflag = ee ? state.smflag & ~value : state.smflag | value;
        break;
    default:
        if (ee && id >= 0x80000000u && id <= 0x80000002u)
        {
            state.software[id - 0x80000000u] = value;
        }
        else
        {
            accepted = false;
        }
        break;
    }
    return {state, accepted};
}

// Only an explicitly accepted reboot event uses this projection.
constexpr s_sif_mailboxes observe_sif_reboot(s_sif_mailboxes state)
{
    state.smcom = 0;
    state.smflag = 0;
    state.msflag = 0;
    state.software[2] = 0;
    return state;
}
}
