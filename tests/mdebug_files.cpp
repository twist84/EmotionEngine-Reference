#include <ee_reference/mdebug_files.hpp>

namespace elf = ee_reference::elf;
using e = elf::e_mdebug_file_error;

template<std::size_t t_size>
constexpr void put(std::array<std::uint8_t,t_size>& bytes,std::size_t offset,
    std::uint32_t value,unsigned width=4u)
{
    for (unsigned i = 0u; i < width; ++i)
    {
        bytes[offset+i] = static_cast<std::uint8_t>(value >> (8u*i));
    }
}

constexpr std::array<std::uint8_t,384> complete_fixture()
{
    std::array<std::uint8_t,384> bytes{};
    put(bytes,0u,0x01007009u);
    put(bytes,24u,2u); put(bytes,28u,96u);       // PDRs
    put(bytes,32u,2u); put(bytes,36u,200u);      // locals
    put(bytes,56u,16u); put(bytes,60u,224u);     // local strings
    put(bytes,72u,2u); put(bytes,76u,240u);
    put(bytes,96u,0x20u); put(bytes,100u,0u);
    put(bytes,148u,0x30u); put(bytes,152u,0u);
    put(bytes,200u,4u); put(bytes,204u,0x1020u); put(bytes,208u,6u);
    put(bytes,212u,4u); put(bytes,216u,0x2034u); put(bytes,220u,14u);
    bytes[224]='a'; bytes[228]=0x80u; bytes[229]='f';
    bytes[232]='b'; bytes[236]='g';
    put(bytes,240u,0x1000u); put(bytes,252u,8u); put(bytes,260u,1u);
    put(bytes,280u,0u,2u); put(bytes,282u,1u,2u);
    put(bytes,312u,0x2000u); put(bytes,320u,8u); put(bytes,324u,8u);
    put(bytes,328u,1u); put(bytes,332u,1u);
    put(bytes,352u,1u,2u); put(bytes,354u,1u,2u);
    return bytes;
}

int main()
{
    auto bytes = complete_fixture();
    auto view = elf::c_mdebug_files::open(bytes,0u,96u);
    if (!view)
    {
        return 1;
    }
    const auto first = view->file(0u);
    const auto second = view->file(1u);
    const auto a = view->association(0u,0u);
    const auto b = view->association(1u,0u);
    if (!first || !second || !first->name || !second->name ||
        first->name->size() != 1u || (*first->name)[0] != 'a' ||
        (*second->name)[0] != 'b' || !a || !b ||
        a->procedure_index != 0u || a->symbol_index != 0u ||
        b->procedure_index != 1u || b->symbol_index != 1u ||
        a->symbol_name.size() != 2u || a->symbol_name[0] != 0x80u ||
        b->symbol_name[0] != 'g' || !a->procedure_symbol_type || !b->procedure_symbol_type ||
        a->procedure.address != 0x20u || a->symbol.value != 0x1020u ||
        !a->candidate_matches_symbol_value || b->candidate_matches_symbol_value ||
        b->file_relative_address_candidate != 0x2030u ||
        view->descriptor(2u) || view->file(2u) || view->association(1u,1u))
    {
        return 2;
    }
    // Both FDRs can reference the same PDR with different local symbols.
    put(bytes,352u,0u,2u);
    const auto shared = view->association(1u,0u);
    if (!shared || shared->procedure_index != 0u || shared->symbol_index != 1u)
    {
        return 3;
    }
    put(bytes,352u,1u,2u);
    put(bytes,354u,0x8000u,2u);
    const auto count = view->file(1u);
    if (count || count.error() != e::disputed_procedure_count ||
        view->descriptor(1u)->procedures_count_raw != 0x8000u)
    {
        return 4;
    }
    put(bytes,354u,1u,2u);
    put(bytes,352u,0x8000u,2u);
    const auto base = view->file(1u);
    if (base || base.error() != e::procedures_range ||
        view->descriptor(1u)->procedures_base_raw != 0x8000u)
    {
        return 5;
    }
    put(bytes,352u,1u,2u);
    put(bytes,320u,0xffffffffu);
    const auto range = view->file(1u);
    if (range || range.error() != e::strings_range)
    {
        return 6;
    }
    put(bytes,320u,8u); put(bytes,328u,0xffffffffu);
    const auto symbols = view->file(1u);
    if (symbols || symbols.error() != e::symbols_range)
    {
        return 7;
    }
    put(bytes,328u,1u); put(bytes,152u,1u);
    const auto symbol = view->association(1u,0u);
    if (symbol || symbol.error() != e::symbol_index)
    {
        return 8;
    }
    put(bytes,152u,0u); put(bytes,212u,7u); bytes[239]='z';
    const auto name = view->association(1u,0u);
    if (name || name.error() != e::name_range)
    {
        return 9;
    }
    put(bytes,212u,4u); bytes[239]=0u;
    put(bytes,316u,0xffffffffu); put(bytes,312u,0xfffffff0u);
    put(bytes,220u,2u);
    const auto missing = view->file(1u);
    const auto nonproc = view->association(1u,0u);
    if (!missing || missing->name || !nonproc || nonproc->procedure_symbol_type ||
        nonproc->file_relative_address_candidate != 0x100000020ULL)
    {
        return 10;
    }
    // Reopen header with no string table and a stale raw offset.
    put(bytes,56u,0u); put(bytes,60u,0xffffffffu);
    put(bytes,320u,0u); put(bytes,324u,0u);
    view = elf::c_mdebug_files::open(bytes,0u,96u);
    if (!view || !view->file(1u) || !view->file(1u)->strings.empty() ||
        view->association(1u,0u))
    {
        return 11;
    }
    return 0;
}
