#include <ee_reference/primary_constraints.hpp>
#include <ee_reference/primary_device_constraints.hpp>
#include <ee_reference/vu_state.hpp>

#include <bit>

namespace ee=ee_reference;
namespace d=ee_reference::devices;

// Expectations from the pinned PCSX2 HardwareTests READMEs and source.
// These are projections with prepared inputs, not an execution of the
// original console programs or a newly acquired hardware trace.
int main()
{
    constexpr auto canonical=ee::decode_ee(0x4bc209ffu);
    constexpr auto modified=ee::decode_ee(0x4b8209ffu);
    if (!canonical.instruction || canonical.instruction!=modified.instruction ||
        canonical.instruction->name!="vclipw" ||
        canonical.status!=ee::e_selector_status::recognized ||
        modified.status!=ee::e_selector_status::recognized ||
        ee::specified_encoding_fields(*canonical.instruction,canonical.word)!=ee::e_spec_constraint::matches ||
        ee::specified_encoding_fields(*modified.instruction,modified.word)!=ee::e_spec_constraint::outside)
    {
        return 1;
    }
    constexpr ee::s_vu_vector fs{std::bit_cast<std::uint32_t>(100.0f),
        std::bit_cast<std::uint32_t>(-201.0f),std::bit_cast<std::uint32_t>(100.0f),0u};
    constexpr auto w=std::bit_cast<std::uint32_t>(50.0f);
    const auto judgment=ee::specified_vu_clip(0u,fs,w);
    const auto next=ee::specified_vu_clip(judgment,fs,w);
    if ((judgment&63u)!=0x19u || (next&63u)!=0x19u)
    {
        return 2;
    }
    // Supply the reported store-refill classification and example
    // cancelled PC, not an inferred exception from arbitrary memory.
    constexpr auto fault=ee::specified_address_fault(ee::e_spec_address_fault::refill,
        true,0x123u,0u,0u);
    if (!fault || fault->bad_vaddr!=0x123u || fault->exception_code!=3u ||
        fault->vector!=ee::e_spec_exception_vector::refill)
    {
        return 3;
    }
    const auto entry=ee::specified_level1_entry({0x119ad0u,0u,0u,0u,0u},
        fault->exception_code,fault->vector,false);
    if (!entry || entry->epc!=0x119ad0u)
    {
        return 4;
    }
    const auto undefined=d::specified_vif_command(1u,0x12000000u);
    const auto flush=d::specified_vif_command(1u,0x11000000u);
    const auto flushe=d::specified_vif_command(1u,0x10000000u);
    const auto flusha=d::specified_vif_command(1u,0x13000000u);
    if (!undefined || undefined->availability!=d::e_specified_vif_availability::unspecified ||
        undefined->payload_words || !flush || !flushe || !flusha ||
        !flush->waits_for_micro_end || !flushe->waits_for_micro_end ||
        !flusha->waits_for_micro_end)
    {
        return 5;
    }
    // Preserve reported ER1 samples; do not synthesize the transition
    // or claim that the undefined command has defined wait semantics.
    const auto before=d::specified_vif_status(1u,0u);
    const auto after=d::specified_vif_status(1u,0x2000u);
    if (!before || !after || (before->fields&0x2000u)!=0u ||
        (after->fields&0x2000u)!=0x2000u || after->outside_fields!=0u)
    {
        return 6;
    }
    return 0;
}
