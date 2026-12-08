// Optional libFuzzer harness; synthetic inputs only, no peer or retail data.
#include <ee_reference/device_streams.hpp>
#include <ee_reference/dwarf1.hpp>
#include <ee_reference/elf.hpp>
#include <ee_reference/mdebug.hpp>
#include <ee_reference/ps2gdb_payload.hpp>
#include <ee_reference/vutrace.hpp>

#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <limits>
#include <span>
#include <string_view>

namespace d = ee_reference::devices;
namespace e = ee_reference::elf;
namespace a = ee_reference::analysis;

using t_bytes = std::span<const std::uint8_t>;

void require(bool condition,const char* message)
{
    if (!condition)
    {
        std::fprintf(stderr,"reference fuzz invariant: %s\n",message);
        std::abort();
    }
}

bool within(t_bytes outer,t_bytes inner)
{
    // Address comparison as integers: avoid subtraction of unrelated pointers
    // if a broken parser returns a non-borrowed span.
    const auto first=reinterpret_cast<std::uintptr_t>(outer.data());
    const auto second=reinterpret_cast<std::uintptr_t>(inner.data());
    return second>=first && second-first<=outer.size() &&
        inner.size()<=outer.size()-(second-first);
}

std::uint32_t word(t_bytes bytes)
{
    std::uint32_t result{};
    for (std::size_t i=0u;i<4u && i<bytes.size();++i)
    {
        result|=std::uint32_t{bytes[i]}<<(8u*i);
    }
    return result;
}

// Exercise bounded first/middle/last entries; even a table with many
// aliases into a long string table cannot multiply this sampling budget.
void fuzz_elf_table(const e::c_file& file,std::size_t i,const e::s_section& s)
{
    const bool symbols=s.type==e::sht_symtab || s.type==e::sht_dynsym;
    const auto count=symbols?file.symbol_count(i):file.relocation_count(i);
    if (!count)
    {
        if (symbols)
        {
            require(!file.symbol(i,0u),"ELF malformed symbol table");
        }
        else
        {
            require(!file.relocation(i,0u),"ELF malformed relocation table");
        }
        return;
    }
    require(s.entsize!=0u && *count==s.size/s.entsize,"ELF count");
    if (symbols)
    {
        require(!file.symbol(i,*count) && !file.symbol(i,std::numeric_limits<std::size_t>::max()),
            "ELF symbol end");
    }
    else
    {
        require(!file.relocation(i,*count) &&
            !file.relocation(i,std::numeric_limits<std::size_t>::max()),"ELF relocation end");
    }
    if (*count==0u)
    {
        return;
    }
    const auto data=file.section_bytes(i);
    require(data.has_value(),"ELF table storage");
    for (const std::size_t j : {std::size_t{0},*count/2u,*count-1u})
    {
        require(j<data->size()/s.entsize,"ELF sampled entry bounds");
        const auto raw=data->subspan(j*s.entsize,s.entsize);
        if (symbols)
        {
            const auto names=file.section_bytes(s.link);
            require(names.has_value(),"ELF symbol string storage");
            const auto offset=word(raw);
            const auto shndx=word(raw.subspan(14u,2u));
            // A validated nonempty string table has a trailing NUL.
            const bool valid=offset<names->size() && shndx!=0xffffu &&
                (shndx==0u || shndx>=0xff00u || shndx<file.header().shnum);
            const auto sym=file.symbol(i,j);
            require(sym.has_value()==valid,"ELF symbol validity");
            if (sym)
            {
                const auto name=t_bytes(reinterpret_cast<const std::uint8_t*>(sym->name.data()),
                    sym->name.size());
                require(sym->name_offset==offset && sym->value==word(raw.subspan(4u)) &&
                    sym->size==word(raw.subspan(8u)) && sym->info==raw[12u] &&
                    sym->other==raw[13u] && sym->shndx==shndx,"ELF symbol raw fields");
                require(within(*names,name) && name.data()==names->data()+offset &&
                    name.size()<names->size()-offset && (*names)[offset+name.size()]==0u,
                    "ELF symbol borrowed name and terminator");
                for (const auto c:name)
                {
                    require(c!=0u,"ELF symbol embedded terminator");
                }
            }
        }
        else
        {
            const auto info=word(raw.subspan(4u));
            const bool sony=e::sony_module(file.header().kind());
            const auto rel=file.relocation(i,j);
            const auto linked=file.symbol_count(s.link);
            require(rel.has_value()==(sony || (linked && (info>>8u)<*linked)),
                "ELF relocation symbol domain");
            if (rel)
            {
                require(rel->offset==word(raw) && rel->info==info && rel->type==(info&255u) &&
                    rel->symbol_field==(info>>8u) && rel->domain==(sony?
                    e::e_relocation_domain::sony_module:e::e_relocation_domain::ordinary_elf),
                    "ELF relocation raw fields");
                require(rel->explicit_addend.has_value()==(s.type==e::sht_rela),
                    "ELF relocation addend presence");
                if (rel->explicit_addend)
                {
                    const auto addend=word(raw.subspan(8u));
                    const auto expected=std::int64_t{addend}-
                        (addend>=0x80000000u?0x100000000LL:0LL);
                    require(*rel->explicit_addend==expected,"ELF RELA signed addend");
                }
            }
        }
    }
}

void fuzz_elf(t_bytes bytes)
{
    const auto file=e::c_file::open(bytes);
    if (!file)
    {
        return;
    }
    const auto& h=file->header();
    for (std::size_t i=0u;i<h.phnum;++i)
    {
        const auto p=file->program(i);
        const auto data=file->program_bytes(i);
        require(p && data && within(bytes,*data),"ELF program bounds");
        require(p->offset<=bytes.size() && data->size()==p->filesz &&
            data->data()==bytes.data()+p->offset,"ELF program identity");
    }
    unsigned table_budget=64u;
    for (std::size_t i=0u;i<h.shnum;++i)
    {
        const auto s=file->section(i);
        require(s.has_value(),"ELF section index");
        const auto data=file->section_bytes(i);
        if (data)
        {
            require(within(bytes,*data) && s->offset<=bytes.size() &&
                data->size()==s->size && data->data()==bytes.data()+s->offset,
                "ELF section bounds and identity");
        }
        if (table_budget!=0u && (s->type==e::sht_symtab || s->type==e::sht_dynsym ||
            s->type==e::sht_rel || s->type==e::sht_rela))
        {
            --table_budget;
            fuzz_elf_table(*file,i,*s);
        }
        const auto name=file->section_name(i);
        if (name && !name->empty())
        {
            require(within(bytes,t_bytes(reinterpret_cast<const std::uint8_t*>(name->data()),
                name->size())),"ELF borrowed name");
        }
    }
    require(!file->program(h.phnum) && !file->section(h.shnum),"ELF end index");
    require(!file->symbol(h.shnum,0u) && !file->relocation(h.shnum,0u),
        "ELF table end index");
}

void fuzz_dwarf(t_bytes bytes)
{
    const auto result=e::read_dwarf1(bytes,128u,256u);
    if (!result)
    {
        require(result.error().offset<=bytes.size(),"DWARF error offset");
        return;
    }
    require(result->records.size()<=128u && result->attributes.size()<=256u,
        "DWARF resource bounds");
    std::size_t offset{},attribute{};
    for (const auto& record:result->records)
    {
        require(record.offset==offset && !record.raw.empty() && within(bytes,record.raw) &&
            record.raw.data()==bytes.data()+offset,"DWARF contiguous records");
        require(record.attribute_begin==attribute &&
            attribute<=result->attributes.size() &&
            record.attribute_count<=result->attributes.size()-attribute,"DWARF attribute extent");
        for (std::size_t i=0u;i<record.attribute_count;++i)
        {
            const auto& field=result->attributes[attribute+i];
            require(field.offset>=offset && field.offset-offset<record.raw.size() &&
                within(record.raw,field.raw_value) && within(field.raw_value,field.payload),
                "DWARF borrowed attribute");
        }
        attribute+=record.attribute_count;
        offset+=record.raw.size();
    }
    require(offset==bytes.size() && attribute==result->attributes.size(),"DWARF full extent");
}

void fuzz_mdebug(t_bytes bytes)
{
    // Header offset and extent are independent caller-provided coordinates.
    if (bytes.size()<8u)
    {
        return;
    }
    const auto offset=word(bytes.first(4u));
    const auto length=word(bytes.subspan(4u,4u));
    bytes=bytes.subspan(8u);
    const auto result=e::c_mdebug::open(bytes,offset,length);
    if (!result)
    {
        return;
    }
    const auto& tables=result->header().tables;
    for (const auto& table:tables)
    {
        if (table.count!=0u || table.bytes!=0u)
        {
            require(table.offset<=bytes.size() && table.bytes<=bytes.size()-table.offset,
                "MDEBUG table range");
        }
    }
    const auto count=tables[static_cast<unsigned>(e::e_mdebug_table::procedures)].count;
    require(!result->procedure_bytes(count) && !result->procedure(count),"MDEBUG procedure end");
    if (count!=0u)
    {
        const auto tail=result->procedure_bytes(count-1u);
        require(tail && within(bytes,*tail) && result->procedure(count-1u).has_value(),
            "MDEBUG procedure tail");
    }
    for (bool external:{false,true})
    {
        const auto n=tables[static_cast<unsigned>(external?e::e_mdebug_table::externals:
            e::e_mdebug_table::locals)].count;
        require(!result->symbol_bytes(external,n) && !result->symbol(external,n),
            "MDEBUG symbol end");
        if (n!=0u)
        {
            const auto tail=result->symbol_bytes(external,n-1u);
            require(tail && within(bytes,*tail) && result->symbol(external,n-1u).has_value(),
                "MDEBUG symbol tail");
        }
    }
}

void fuzz_vif(t_bytes bytes)
{
    std::optional<d::s_vif_cycle> cycle{};
    std::size_t offset{};
    for (unsigned i=0u;i<64u;++i)
    {
        const auto result=d::read_vif_entry(bytes,offset,cycle);
        if (!result)
        {
            break;
        }
        require(result->offset==offset && result->next_offset>offset &&
            result->next_offset<=bytes.size() &&
            result->next_offset-offset==4u+4u*result->payload.words,"VIF progression");
        require(result->code.raw==word(bytes.subspan(offset,4u)),"VIF raw command");
        if (result->code.command==1u)
        {
            cycle=d::s_vif_cycle{result->code.immediate&255u,result->code.immediate>>8u};
        }
        require(result->next_cycle.has_value()==cycle.has_value() &&
            (!cycle || (result->next_cycle->cl==cycle->cl && result->next_cycle->wl==cycle->wl)),
            "VIF cycle state");
        offset=result->next_offset;
    }
}

void fuzz_gif(t_bytes bytes)
{
    std::size_t offset{};
    for (unsigned i=0u;i<64u;++i)
    {
        const auto result=d::read_gif_entry(bytes,offset);
        if (!result)
        {
            break;
        }
        require(result->offset==offset && result->next_offset>offset &&
            result->next_offset<=bytes.size() &&
            result->next_offset-offset==16u+16u*result->payload_qwords,"GIF progression");
        const auto low=word(bytes.subspan(offset,4u));
        const auto high=word(bytes.subspan(offset+4u,4u));
        const unsigned nloop=low&0x7fffu, raw=high>>28u, flg=(high>>26u)&3u;
        const unsigned items=nloop*(raw==0u?16u:raw);
        const unsigned want=flg==0u?items:flg==1u?(items+1u)/2u:nloop;
        require(result->payload_qwords==want && result->tag.eop==((low&0x8000u)!=0u),
            "GIF independent count");
        offset=result->next_offset;
    }
}

void fuzz_dma(t_bytes bytes)
{
    if (bytes.size()<9u)
    {
        return;
    }
    const auto base=word(bytes.first(4u));
    auto pc=word(bytes.subspan(4u,4u));
    const bool tie=(bytes[8]&1u)!=0u;
    d::s_dma_stack stack{};
    bytes=bytes.subspan(9u);
    for (unsigned i=0u;i<64u;++i)
    {
        const auto result=d::read_dma_capture_entry(bytes,base,pc,stack,tie);
        if (!result)
        {
            break;
        }
        require(pc>=base && std::uint64_t{pc}-base+16u<=bytes.size() &&
            result->tadr==pc && result->step.stack.size<=2u,"DMA tag/stack range");
        require(result->payload_offset<=bytes.size() &&
            result->payload_size<=bytes.size()-result->payload_offset &&
            result->payload_size==16u*result->tag.qwc,"DMA payload range");
        if (result->step.terminal)
        {
            break;
        }
        require(result->step.next_tag.has_value(),"DMA nonterminal next tag");
        pc=*result->step.next_tag;
        stack=result->step.stack;
    }
}

void fuzz_trace(t_bytes bytes)
{
    auto reader=d::c_vutrace_reader::open(bytes);
    if (!reader)
    {
        return;
    }
    std::size_t last{};
    for (unsigned i=0u;i<64u;++i)
    {
        const auto result=reader->next();
        if (!result)
        {
            require(result.error().offset<=bytes.size(),"VUTR error offset");
            const auto again=reader->next();
            require(!again && again.error().code==d::e_vutrace_error::failed_reader,
                "VUTR sticky error");
            break;
        }
        if (!*result)
        {
            break;
        }
        const auto& snapshot=reader->snapshot();
        require(snapshot.index==i && snapshot.packet_offset>last &&
            snapshot.packet_offset<bytes.size() && bytes[snapshot.packet_offset]=='P' &&
            snapshot.pc()<16384u && snapshot.pc()%8u==0u,"VUTR snapshot coordinates");
        last=snapshot.packet_offset;
    }
}

void fuzz_gdb(t_bytes bytes)
{
    const std::string_view text(reinterpret_cast<const char*>(bytes.data()),bytes.size());
    const auto result=a::decode_ps2gdb_payload(text);
    if (text.size()!=1440u)
    {
        require(!result && result.error()==a::e_ps2gdb_payload_error::extent,"GDB extent");
        return;
    }
    bool valid=true;
    for (const auto byte:bytes)
    {
        valid &= (byte>='0' && byte<='9') || (byte>='a' && byte<='f') ||
            (byte>='A' && byte<='F');
    }
    require(result.has_value()==valid,"GDB hex syntax");
    if (result)
    {
        for (std::size_t slot=0u;slot<result->size();++slot)
        {
            std::uint64_t want{};
            for (unsigned i=0u;i<8u;++i)
            {
                const auto nibble=[](unsigned c)
                {
                    return c<='9'?c-'0':(c|32u)-'a'+10u;
                };
                const auto j=slot*16u+i*2u;
                want|=std::uint64_t{nibble(bytes[j])*16u+nibble(bytes[j+1u])}<<(8u*i);
            }
            require((*result)[slot]==want,"GDB independent byte projection");
        }
    }
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data,std::size_t size)
{
    if (size==0u || size>65536u)
    {
        return 0;
    }
    const t_bytes bytes(data+1u,size-1u);
    switch (data[0]&7u)
    {
    case 0u: fuzz_elf(bytes); break;
    case 1u: fuzz_dwarf(bytes); break;
    case 2u: fuzz_mdebug(bytes); break;
    case 3u: fuzz_vif(bytes); break;
    case 4u: fuzz_gif(bytes); break;
    case 5u: fuzz_dma(bytes); break;
    case 6u: fuzz_trace(bytes); break;
    case 7u: fuzz_gdb(bytes); break;
    }
    return 0;
}
