#include <ee_reference/ps2gdb_payload.hpp>

#include <string>

namespace a=ee_reference::analysis;
using k=a::e_ps2gdb_slot_kind;
using e=a::e_ps2gdb_payload_error;

int main()
{
    std::string payload(a::ps2gdb_payload_hex_size,'0');
    // Independent literal with distinct byte order and mixed-case hex.
    for (std::size_t i=0u;i<a::ps2gdb_register_count;++i)
    {
        payload.replace(i*16u,16u,"eFcDaB8967452301");
    }
    payload.replace(32u*16u,16u,"78563412efcdab90");
    payload.replace(89u*16u,16u,"ffffffffffffffff");
    const auto result=a::decode_ps2gdb_payload(payload);
    if (!result || result->size()!=90u)
    {
        return 1;
    }
    for (std::size_t i=0u;i<result->size();++i)
    {
        const std::uint64_t expected=i==32u?0x90abcdef12345678ULL:
            i==89u?0xffffffffffffffffULL:0x0123456789abcdefULL;
        if ((*result)[i]!=expected)
        {
            return 2;
        }
    }
    for (unsigned i=0u;i<90u;++i)
    {
        const auto slot=a::ps2gdb_slot(i);
        if (!slot || slot->source_bits!=((i<32u || i==33u || i==34u)?64u:32u))
        {
            return 3;
        }
        if (i<32u && (slot->kind!=k::gpr_low64 || slot->index!=i))
        {
            return 4;
        }
        if (i>=38u && i<70u && (slot->kind!=k::fpr || slot->index!=i-38u))
        {
            return 5;
        }
        if (i>=74u && (slot->kind!=k::cop0_shadow || slot->index!=i-74u))
        {
            return 6;
        }
    }
    if (a::ps2gdb_slot(32u)->kind!=k::cop0 || a::ps2gdb_slot(32u)->index!=12u ||
        a::ps2gdb_slot(33u)->kind!=k::lo_low64 || a::ps2gdb_slot(34u)->kind!=k::hi_low64 ||
        a::ps2gdb_slot(35u)->index!=8u || a::ps2gdb_slot(36u)->index!=13u ||
        a::ps2gdb_slot(37u)->index!=14u || a::ps2gdb_slot(70u)->kind!=k::fcr ||
        a::ps2gdb_slot(70u)->index!=31u || a::ps2gdb_slot(71u)->index!=0u ||
        a::ps2gdb_slot(72u)->kind!=k::opaque || a::ps2gdb_slot(73u)->kind!=k::opaque ||
        a::ps2gdb_slot(90u) || a::ps2gdb_slot(0xffffffffu))
    {
        return 7;
    }
    for (std::size_t i=0u;i<payload.size();++i)
    {
        const auto saved=payload[i];
        payload[i]='x';
        const auto invalid=a::decode_ps2gdb_payload(payload);
        if (invalid || invalid.error()!=e::non_hex)
        {
            return 8;
        }
        payload[i]=saved;
    }
    for (const char invalid : std::array{' ', '+', '-', '\0', 'g'})
    {
        payload[0]=invalid;
        const auto parsed=a::decode_ps2gdb_payload(payload);
        if (parsed || parsed.error()!=e::non_hex)
        {
            return 9;
        }
    }
    for (const auto extent : std::array<std::size_t,3>{0u,1u,1439u})
    {
        const auto truncated=a::decode_ps2gdb_payload(std::string_view(payload).substr(0u,extent));
        if (truncated || truncated.error()!=e::extent)
        {
            return 10;
        }
    }
    payload.push_back('0');
    const auto oversized=a::decode_ps2gdb_payload(payload);
    return !oversized && oversized.error()==e::extent?0:11;
}
