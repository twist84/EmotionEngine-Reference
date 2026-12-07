#pragma once

#include <ee_reference/primary_gif_constraints.hpp>
#include <ee_reference/primary_gs_constraints.hpp>
#include <ee_reference/primary_ipu_constraints.hpp>
#include <ee_reference/primary_sif_constraints.hpp>

#include <vector>

namespace ee_reference::devices
{
enum class e_primary_hardware_space { ee_mmio,gs_ad,gs_privileged_index };

struct s_primary_hardware_register
{
    std::string_view domain,name;
    e_primary_hardware_space space;
    std::uint32_t location;
    std::optional<unsigned> instance;
    std::string_view manual;
    unsigned first_page,last_page;
    std::optional<std::uint64_t> documented_mask,read_mask,write_mask;
    std::optional<e_specified_register_access> access;
    std::optional<unsigned> width_bits;
    std::optional<bool> requires_stopped,requires_pause;
    bool width_conflict;
    std::optional<std::uint64_t> required_one_mask,required_zero_mask;
};

// Inventory of scoped primary register observations, not all PS2
// registers. Preserve domain-specific masks and access limitations;
// do not derive read/write masks from a combined documented mask.
inline std::vector<s_primary_hardware_register> primary_hardware_registers()
{
    using space = e_primary_hardware_space;
    using access = e_specified_register_access;
    using row = s_primary_hardware_register;
    std::vector<row> rows;
    rows.reserve(137u);
    rows.push_back({"intc","STAT",space::ee_mmio,0x1000f000u,{},"EE-HW",28u,31u,
        specified_intc_bits,{},{},access::read_write,{},{},{},false,{},{}});
    rows.push_back({"intc","MASK",space::ee_mmio,0x1000f010u,{},"EE-HW",28u,31u,
        specified_intc_bits,{},{},access::read_write,{},{},{},false,{},{}});
    constexpr std::string_view timer_names[] = {"COUNT","MODE","COMP","HOLD"};
    for (unsigned unit = 0u; unit < 4u; ++unit)
    {
        for (unsigned index = 0u; index < 4u; ++index)
        {
            if (const auto reg = specified_timer_register(unit,static_cast<e_specified_timer_register>(index)))
            {
                rows.push_back({"timer",timer_names[index],space::ee_mmio,reg->address,unit,
                    "EE-HW",34u,39u,reg->documented_mask,{},{},{},{},{},{},false,{},{}});
            }
        }
    }
    constexpr std::string_view dmac_names[] = {"CTRL","STAT","PCR","SQWC","RBOR","RBSR","STADR","ENABLER","ENABLEW"};
    for (unsigned index = 0u; index < 9u; ++index)
    {
        if (const auto reg = specified_dmac_register(static_cast<e_specified_dmac_register>(index)))
        {
            rows.push_back({"dmac",dmac_names[index],space::ee_mmio,reg->address,{},"EE-HW",
                reg->printed_page,reg->printed_page,reg->documented_mask,{},{},reg->access,{},{},{},false,{},{}});
        }
    }
    constexpr std::string_view channel_names[] = {"CHCR","MADR","QWC","TADR","ASR0","ASR1","SADR"};
    for (unsigned channel = 0u; channel < 10u; ++channel)
    {
        for (unsigned index = 0u; index < 7u; ++index)
        {
            if (const auto reg = specified_dmac_channel_register(channel,static_cast<e_specified_dmac_channel_register>(index)))
            {
                rows.push_back({"dmac_channel",channel_names[index],space::ee_mmio,reg->address,channel,"EE-HW",
                    reg->printed_page,reg->printed_page,reg->documented_mask,{},{},reg->access,{},{},{},false,{},{}});
            }
        }
    }
    constexpr std::string_view vif_names[] = {"STAT","FBRST","ERR","MARK","CYCLE","MODE","NUM","MASK","CODE",
        "ITOPS","BASE","OFST","TOPS","ITOP","TOP","R0","R1","R2","R3","C0","C1","C2","C3"};
    for (unsigned unit = 0u; unit < 2u; ++unit)
    {
        for (unsigned index = 0u; index < 23u; ++index)
        {
            if (const auto reg = specified_vif_register(unit,static_cast<e_specified_vif_register>(index)))
            {
                rows.push_back({"vif",vif_names[index],space::ee_mmio,reg->address,unit,"EE-HW",
                    reg->printed_page,reg->printed_page,reg->documented_mask,{},reg->writable_mask,reg->access,{},
                    reg->requires_stopped,{},reg->width_conflict,{},{}});
            }
        }
    }
    constexpr std::string_view gif_names[] = {"CTRL","MODE","STAT","TAG0","TAG1","TAG2","TAG3","CNT","P3CNT","P3TAG"};
    for (unsigned index = 0u; index < 10u; ++index)
    {
        if (const auto reg = specified_gif_register(static_cast<e_specified_gif_register>(index)))
        {
            rows.push_back({"gif",gif_names[index],space::ee_mmio,reg->address,{},"EE-HW",
                reg->printed_page,reg->printed_page,reg->documented_mask,{},{},reg->access,{},{},reg->requires_pause,false,{},{}});
        }
    }
    constexpr std::string_view gs_names[] = {"BITBLTBUF","TRXPOS","TRXREG","TRXDIR","HWREG"};
    for (unsigned index = 0u; index < 5u; ++index)
    {
        if (const auto reg = specified_gs_transfer_register(static_cast<e_specified_gs_transfer_register>(index)))
        {
            rows.push_back({"gs_transfer",gs_names[index],space::gs_ad,reg->address,{},"GS-HW",
                reg->printed_page,reg->printed_page,reg->documented_mask,{},{},reg->access,64u,{},{},false,{},{}});
        }
    }
    constexpr std::string_view privileged_names[] = {"CSR","IMR","BUSDIR","SIGLBLID"};
    for (unsigned index = 0u; index < 4u; ++index)
    {
        if (const auto reg = specified_gs_privileged_register(static_cast<e_specified_gs_privileged_register>(index)))
        {
            rows.push_back({"gs_privileged",privileged_names[index],space::gs_privileged_index,reg->index,{},"GS-HW",
                reg->printed_page,reg->printed_page,{},reg->read_mask,reg->write_mask,reg->access,{},{},{},false,
                reg->required_one_mask,reg->required_zero_mask});
        }
    }
    constexpr std::string_view ipu_names[] = {"CMD","CTRL","BP","TOP"};
    for (unsigned index = 0u; index < 4u; ++index)
    {
        if (const auto reg = specified_ipu_register(static_cast<e_specified_ipu_register>(index)))
        {
            rows.push_back({"ipu",ipu_names[index],space::ee_mmio,reg->address,{},"EE-HW",
                reg->printed_page,reg->printed_page,{},reg->read_mask,reg->write_mask,reg->access,reg->width_bits,
                {},{},false,{},{}});
        }
    }
    for (bool input : {false,true})
    {
        const auto fifo = specified_ipu_fifo(input);
        rows.push_back({"ipu",input ? "INPUT_FIFO" : "OUTPUT_FIFO",space::ee_mmio,fifo.address,{},"EE-HW",
            23u,23u,{},{},{},fifo.access,fifo.width_bits,{},{},false,{},{}});
    }
    rows.push_back({"sif","SMFLG",space::ee_mmio,specified_sif_smflg_address,{},"EE-HW",
        24u,24u,{},{},{},{},{},{},{},false,{},{}});
    return rows;
}
}
