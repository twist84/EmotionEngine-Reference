// Optional libFuzzer harness; synthetic inputs only, no peer or retail data.
#include <ee_reference/device_streams.hpp>
#include <ee_reference/dwarf1.hpp>
#include <ee_reference/dwarf1_associations.hpp>
#include <ee_reference/discovery.hpp>
#include <ee_reference/elf.hpp>
#include <ee_reference/mdebug.hpp>
#include <ee_reference/mdebug_files.hpp>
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
    e::c_name_lookup lookup;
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
            const auto bounded=file.symbol_with_lookup(i,j,lookup);
            require(sym.has_value()==valid,"ELF symbol validity");
            if (bounded || bounded.error().code!=e::e_error::name_work_limit)
            {
                require(bounded.has_value()==sym.has_value(),"ELF bounded symbol validity");
                if (bounded && sym)
                {
                    require(bounded->name==sym->name && bounded->name.data()==sym->name.data(),
                        "ELF bounded borrowed name identity");
                }
                else if (!bounded && !sym)
                {
                    require(bounded.error().code==sym.error().code,"ELF bounded symbol error");
                }
            }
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

// Sample at most 32 candidate coordinates. Independently count all
// memory intersections, not just executable/file-backed intersections.
void fuzz_mapping(const e::c_file& file,std::uint32_t address,std::uint32_t size)
{
    const auto begin=std::uint64_t{address},end=begin+size;
    unsigned intersections=0u;
    bool overflow=false;
    std::optional<std::size_t> selected;
    for (unsigned i=0u;i<file.header().phnum;++i)
    {
        const auto p=*file.program(i);
        if (p.type!=e::pt_load || p.memsz==0u)
        {
            continue;
        }
        const auto stop=std::uint64_t{p.vaddr}+p.memsz;
        overflow=overflow || stop>0x100000000ULL;
        if (p.vaddr<end && begin<stop)
        {
            ++intersections;
            selected=i;
        }
    }
    for (bool executable:{false,true})
    {
        const auto result=executable?a::map_executable(file,address,size):
            a::map_file_backed_words(file,address,size);
        bool expected=false;
        if (file.header().kind()==e::e_file_kind::executable && size!=0u &&
            address%4u==0u && size%4u==0u && end<=0x100000000ULL &&
            !overflow && intersections==1u)
        {
            const auto p=*file.program(*selected);
            expected=begin>=p.vaddr && end<=std::uint64_t{p.vaddr}+p.filesz &&
                (!executable || (p.flags&1u)!=0u);
        }
        require(result.has_value()==expected,"ELF unique linked mapping");
        if (result)
        {
            const auto p=*file.program(*selected);
            const auto delta=address-p.vaddr;
            const auto raw=*file.program_bytes(*selected);
            require(result->program_index==*selected &&
                result->file_offset==std::uint64_t{p.offset}+delta &&
                result->bytes.size()==size && within(raw,result->bytes) &&
                result->bytes.data()==raw.data()+delta,"ELF mapped bytes identity");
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
    fuzz_mapping(*file,h.entry,4u);
    for (unsigned i=0u;i<h.phnum && i<8u;++i)
    {
        const auto p=*file->program(i);
        fuzz_mapping(*file,p.vaddr,4u);
        fuzz_mapping(*file,p.vaddr,p.filesz);
        fuzz_mapping(*file,static_cast<std::uint32_t>(std::uint64_t{p.vaddr}+p.filesz),4u);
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
    // Use an independent linear exact-start lookup, not the association
    // helper's binary search. Only validated parsed sections are passed.
    const auto associations=e::observe_dwarf1_associations(*result);
    std::size_t references=0u,metadata=0u;
    for (const auto& record:result->records)
    {
        if (record.kind!=e::e_dwarf1_record_kind::entry)
        {
            continue;
        }
        const auto tag=*record.tag;
        const bool wanted=tag==0x11u || tag==3u || tag==6u || tag==0x14u || tag==0x1du;
        std::vector<std::uint32_t> low,high;
        std::size_t names=0u,producers=0u;
        for (const auto& field:std::span(result->attributes).subspan(
            record.attribute_begin,record.attribute_count))
        {
            if (field.form()==2u && field.scalar)
            {
                require(references<associations.references.size(),"DWARF reference count");
                const auto& ref=associations.references[references++];
                const auto target=word(field.payload);
                auto expected=target>=bytes.size()?e::e_dwarf1_target::outside:e::e_dwarf1_target::interior;
                for (const auto& item:result->records)
                {
                    if (item.offset==target)
                    {
                        switch (item.kind)
                        {
                        case e::e_dwarf1_record_kind::entry: expected=e::e_dwarf1_target::entry; break;
                        case e::e_dwarf1_record_kind::padding: expected=e::e_dwarf1_target::padding; break;
                        case e::e_dwarf1_record_kind::short_record: expected=e::e_dwarf1_target::short_record; break;
                        case e::e_dwarf1_record_kind::zero_tail: expected=e::e_dwarf1_target::zero_tail; break;
                        }
                    }
                }
                require(ref.source_offset==record.offset && ref.attribute_offset==field.offset &&
                    ref.identifier==field.identifier && ref.target==target && ref.target_kind==expected &&
                    ref.forward==(target>record.offset) &&
                    ref.compilation_unit_end_candidate==(tag==0x11u && field.identifier==0x12u &&
                        target>=bytes.size()),"DWARF exact reference classification");
            }
            names+=field.identifier==0x38u;
            producers+=field.identifier==0x258u;
            if (field.identifier==0x111u && field.scalar)
            {
                low.push_back(word(field.payload));
            }
            if (field.identifier==0x121u && field.scalar)
            {
                high.push_back(word(field.payload));
            }
        }
        if (wanted)
        {
            require(metadata<associations.metadata.size(),"DWARF metadata count");
            const auto& entry=associations.metadata[metadata++];
            auto range=e::e_dwarf1_range::missing;
            if (low.size()>1u || high.size()>1u)
            {
                range=e::e_dwarf1_range::duplicate;
            }
            else if (low.size()==1u && high.size()==1u)
            {
                range=low[0]<high[0]?e::e_dwarf1_range::ordered:
                    low[0]==high[0]?e::e_dwarf1_range::empty:e::e_dwarf1_range::reversed;
            }
            require(entry.offset==record.offset && entry.tag==tag && entry.names.size()==names &&
                entry.producers.size()==producers && entry.low_pc==low && entry.high_pc==high &&
                entry.range==range,"DWARF metadata projection");
            for (const auto name:entry.names)
            {
                require(within(record.raw,name),"DWARF metadata name");
            }
            for (const auto producer:entry.producers)
            {
                require(within(record.raw,producer),"DWARF metadata producer");
            }
        }
    }
    require(references==associations.references.size() && metadata==associations.metadata.size(),
        "DWARF association extent");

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
    const auto files=e::c_mdebug_files::open(bytes,offset,length);
    require(files.has_value(),"MDEBUG file view agrees with raw open");
    const auto& fdr=tables[static_cast<unsigned>(e::e_mdebug_table::files)];
    const auto& strings=tables[static_cast<unsigned>(e::e_mdebug_table::local_strings)];
    const auto& locals=tables[static_cast<unsigned>(e::e_mdebug_table::locals)];
    require(!files->descriptor(fdr.count) && !files->file(fdr.count) &&
        !files->association(fdr.count,0u),"MDEBUG file end");
    // Only independently sampled FDRs and PDR ordinals; input sizes
    // and per-file repeated names do not multiply the sampling budget.
    if (fdr.count!=0u)
    {
        for (const std::size_t i:{std::size_t{0},std::size_t{fdr.count/2u},std::size_t{fdr.count-1u}})
        {
            const auto raw=bytes.subspan(std::size_t{fdr.offset}+i*72u,72u);
            const auto desc=files->descriptor(i);
            require(desc && within(bytes,desc->raw) && desc->raw.data()==raw.data() &&
                desc->raw.size()==72u && desc->address_raw==word(raw) &&
                desc->name_offset_raw==word(raw.subspan(4u)) &&
                desc->strings_base==word(raw.subspan(8u)) && desc->strings_size==word(raw.subspan(12u)) &&
                desc->symbols_base==word(raw.subspan(16u)) && desc->symbols_count==word(raw.subspan(20u)) &&
                desc->procedures_base_raw==word(raw.subspan(40u,2u)) &&
                desc->procedures_count_raw==word(raw.subspan(42u,2u)),"MDEBUG raw FDR");
            const auto context=files->file(i);
            require(!files->association(i,std::numeric_limits<std::size_t>::max()),"MDEBUG ordinal end");
            if (!context)
            {
                require(!files->association(i,0u),"MDEBUG invalid file association");
                continue;
            }
            require(std::uint64_t{desc->strings_base}+desc->strings_size<=strings.count &&
                std::uint64_t{desc->symbols_base}+desc->symbols_count<=locals.count &&
                desc->procedures_count_raw<0x8000u &&
                std::uint32_t{desc->procedures_base_raw}+desc->procedures_count_raw<=count,
                "MDEBUG FDR ranges");
            const auto names=context->strings;
            require(names.size()==desc->strings_size &&
                (strings.count==0u || (within(bytes,names) &&
                names.data()==bytes.data()+strings.offset+desc->strings_base)),"MDEBUG FDR strings");
            const auto check_name=[&](t_bytes name,std::uint32_t start)
            {
                require(start<names.size() && within(names,name) &&
                    name.data()==names.data()+start && name.size()<names.size()-start &&
                    names[start+name.size()]==0u,"MDEBUG association name extent");
                for (auto c:name)
                {
                    require(c!=0u,"MDEBUG association first terminator");
                }
            };
            require(context->name.has_value()==(desc->name_offset_raw!=0xffffffffu),
                "MDEBUG file name presence");
            if (context->name)
            {
                check_name(*context->name,desc->name_offset_raw);
            }
            require(!files->association(i,desc->procedures_count_raw),"MDEBUG procedure ordinal end");
            if (desc->procedures_count_raw!=0u)
            {
                for (const std::size_t ordinal:{std::size_t{0},
                    std::size_t{desc->procedures_count_raw/2u},
                    std::size_t{desc->procedures_count_raw-1u}})
                {
                    const auto assoc=files->association(i,ordinal);
                    const auto pi=std::size_t{desc->procedures_base_raw}+ordinal;
                    const auto p=*result->procedure(pi);
                    bool expected=false;
                    if (p.symbol_index<desc->symbols_count)
                    {
                        const auto sym=*result->symbol(false,std::size_t{desc->symbols_base}+p.symbol_index);
                        expected=sym.string_offset<names.size() &&
                            std::find(names.begin()+sym.string_offset,names.end(),0u)!=names.end();
                        if (assoc)
                        {
                            require(assoc->file_index==i && assoc->procedure_index==pi &&
                                assoc->symbol_index==std::size_t{desc->symbols_base}+p.symbol_index &&
                                assoc->symbol.value==sym.value && assoc->symbol.bits==sym.bits &&
                                assoc->procedure.address==p.address &&
                                assoc->file_relative_address_candidate==std::uint64_t{desc->address_raw}+p.address &&
                                assoc->candidate_matches_symbol_value==(assoc->file_relative_address_candidate==sym.value) &&
                                assoc->procedure_symbol_type==(sym.type()==6u || sym.type()==14u),
                                "MDEBUG association identity");
                            check_name(assoc->symbol_name,sym.string_offset);
                        }
                    }
                    require(assoc.has_value()==expected,"MDEBUG association validity");
                }
            }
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
