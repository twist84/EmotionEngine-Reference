#pragma once

#include <array>
#include <string>
#include <string_view>

namespace ee_ida
{
// Action captions are compile-time, trusted form text, not user input.
// Keep IDA's standard OK/Cancel buttons, and put the full action names
// in vertically stacked radio labels so the native form lays them out.
enum class e_action_dialog
{
    operation, reference_view, elf_view, other_elf_view, entry_action,
    indirect_navigation, instruction_domain, vu_unit, reference_kind, entry_views
};

struct s_action_dialog
{
    std::string_view title, prompt, first, second;
    bool cancel_default = false;
};

inline constexpr std::array<s_action_dialog, 10> action_dialogs{{
    {"Emotion Engine Reference", "Choose a reference operation.",
        "ELF analysis", "Reference views"},
    {"Reference views", "Choose a reference view.",
        "Inspect instructions", "Hardware / ABI"},
    {"ELF analysis", "Select a reference analysis view.",
        "Entry and boundary views", "Other ELF views"},
    {"Other ELF views", "Choose a linked ELF analysis view.",
        "Indirect evidence", "Cross-build matches"},
    {"Entry candidate", "Selected provisional entry. Choose an inspection action.",
        "Inspect flow", "Navigate"},
    {"Indirect observation", "Navigate to the selected linked target or raw table slot.\n"
        "Shift+Enter in the chooser navigates to the transfer instruction.",
        "Target", "Slot", true},
    {"Instruction domain", "Selection is explicit; data is not inferred to be code.",
        "EE / COP2", "VU micro"},
    {"VU micro-memory", "Select VU micro-memory unit.",
        "VU0", "VU1"},
    {"Reference metadata", "Select source-scoped metadata. No hardware access or IDB changes.",
        "Hardware", "ABI"},
    {"Entry and boundary views", "Select a read-only inventory or entry candidate browser.",
        "Entry candidates", "Function boundary reconciliation"}
}};

inline const s_action_dialog& action_dialog(e_action_dialog dialog)
{
    return action_dialogs.at(static_cast<std::size_t>(dialog));
}

inline std::string action_form(const s_action_dialog& dialog)
{
    std::string form;
    if (dialog.cancel_default)
    {
        form += "BUTTON CANCEL* Cancel\n";
    }
    form += dialog.title;
    form += "\n\n\n";
    form += dialog.prompt;
    form += "\n\n<";
    form += dialog.first;
    form += ":R>\n<";
    form += dialog.second;
    form += ":R>>\n";
    return form;
}

enum class e_action_result { first, second, cancelled };

inline constexpr e_action_result action_result(int accepted, unsigned selection)
{
    if (accepted != 1)
    {
        return e_action_result::cancelled;
    }
    switch (selection)
    {
    case 0: return e_action_result::first;
    case 1: return e_action_result::second;
    default: return e_action_result::cancelled;
    }
}
}
