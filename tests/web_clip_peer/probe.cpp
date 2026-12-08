#include <ee_reference/vu_micro_execution.hpp>

#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string_view>

// Only the exact isolated peer FlagPipe body is compiled; this register
// adapter is deliberately not a complete peer VU or guest execution engine.
struct Vu0Regs
{
    std::uint32_t q{}, mac{}, status{}, clip{};
};
#define PS2_VU_INLINE inline
namespace old_peer
{
#include "old.inc"
}
namespace new_peer
{
#include "new.inc"
}
#undef PS2_VU_INLINE

namespace
{
namespace ee = ee_reference;
constexpr unsigned nop = 0x2ffu, lower_nop = 0x8000033cu;
constexpr unsigned clip = 0x01c001ffu | (1u << 11u);
constexpr unsigned fcget = 0x38060000u;
constexpr unsigned set_clip = 0x22000000u;

struct s_case
{
    std::string_view name, events;
};

constexpr std::array cases{
    s_case{"idle", "........."},
    s_case{"clip", "C........"},
    s_case{"set", "S........"},
    s_case{"clip_set", "CS......."},
    s_case{"set_clip", "SC......."},
    s_case{"two_clip_set", "CC.S....."},
    s_case{"tie", "C...S...."},
    s_case{"set_after_retire", "C....S..."},
    s_case{"clip_set_clip", "CSC......"},
    s_case{"same_pair", "B........"},
    s_case{"elapsed_stall", "CSW......"}
};

template<typename t_pipe>
void issue_peer(t_pipe& pipe, Vu0Regs& regs, char event)
{
    // Synthetic event adapter. A same-pair lower FCSET wins by supplied
    // fixture policy; no full peer upper/lower dispatch is being tested.
    if (event == 'S' || event == 'B')
    {
        regs.clip = 0x123u;
        pipe.set_clip(regs.clip, pipe.now() - 4u);
    }
    else if (event == 'C')
    {
        regs.clip = ((regs.clip << 6u) | 1u) & 0xffffffu;
        pipe.set_clip(regs.clip, pipe.now());
    }
    else if (event == 'W')
    {
        pipe.stalls += 3u;
    }
    ++pipe.t;
}

void check(bool ok)
{
    if (!ok)
    {
        std::exit(1);
    }
}
}

int main()
{
    for (const auto& item : cases)
    {
        ee::s_vu_micro_state state{};
        std::array<ee::s_vu_vector, 256> memory{};
        state.timed.registers.clip = 0x15u;
        state.timed.registers.vf[1][0] = 0x40000000u;
        Vu0Regs a{}, b{};
        a.clip = b.clip = 0x15u;
        old_peer::FlagPipe old_pipe;
        new_peer::FlagPipe new_pipe;
        old_pipe.start(a);
        new_pipe.start(b);
        unsigned elapsed = 0u;
        const auto read = [&]()
        {
            auto copy = state;
            auto copy_memory = memory;
            const auto result = ee::execute_vu_micro_pair(copy, copy_memory, ee::e_vu_unit::vu0, fcget, nop);
            check(result && result->stall == 0u);
            const auto native = state.timed.registers.clip;
            check(copy.timed.registers.read_vi(6) == (native & 0xfffu));
            std::cout << item.name << ',' << elapsed << ',' << native << ',' << old_pipe.clip() << ','
                << new_pipe.clip() << ',' << copy.timed.registers.read_vi(6) << '\n';
        };
        read();
        for (const auto event : item.events)
        {
            if (event == 'W')
            {
                ee::advance_vu_timed(state.timed, 3u);
                elapsed += 3u;
            }
            const auto lower = event == 'S' || event == 'B' ? set_clip | 0x123u : lower_nop;
            const auto upper = event == 'C' || event == 'B' ? clip : nop;
            const auto result = ee::execute_vu_micro_pair(state, memory, ee::e_vu_unit::vu0, lower, upper);
            check(result && result->stall == 0u);
            issue_peer(old_pipe, a, event);
            issue_peer(new_pipe, b, event);
            ++elapsed;
            read();
        }
    }
}
