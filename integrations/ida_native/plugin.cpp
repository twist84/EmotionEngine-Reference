#include "function_preview.hpp"
#include "indirect_browser.hpp"
#include "instruction_browser.hpp"
#include "reference_browser.hpp"
#include "comparison_browser.hpp"
#include "action_dialog.hpp"
#include "boundary_browser.hpp"
#include "replacement_planner.hpp"
#include "chunk_inventory.hpp"
#include "owner_metadata.hpp"
#include "reconstruction_snapshot.hpp"
#include "reconstruction_review.hpp"
#include "reconstruction_application.hpp"
#include "reconstruction_preservation.hpp"
#include "overlap_browser.hpp"
#include "overlap_shape.hpp"
#include "chunk_review.hpp"
#include "chunk_evidence.hpp"
#include "data_gap_evidence.hpp"
#include "data_gap_snapshot.hpp"
#include "data_gap_preservation.hpp"
#include "frame_inventory.hpp"
#include "frame_review.hpp"
#include "stack_observation.hpp"
#include "multichunk_plan.hpp"
#include "multichunk_application.hpp"
#include "analysis_trace.hpp"

#include <filesystem>
#include <fstream>
#include <functional>
#include <limits>
#include <utility>

#include <ida.hpp>
#include <idp.hpp>
#include <loader.hpp>
#include <kernwin.hpp>
#include <nalt.hpp>
#include <bytes.hpp>
#include <funcs.hpp>
#include <name.hpp>
#include <auto.hpp>
#include <segment.hpp>
#include <typeinf.hpp>
#include <frame.hpp>
#include <ua.hpp>
#include <xref.hpp>

static_assert(IDA_SDK_VERSION == 940, "This plugin targets IDA 9.4 only.");

namespace
{
int choose_action(ee_ida::e_action_dialog dialog)
{
    const auto form = ee_ida::action_form(ee_ida::action_dialog(dialog));
    ushort selection = 0;
    const auto accepted = ask_form(form.c_str(), &selection);
    switch (ee_ida::action_result(accepted, selection))
    {
    case ee_ida::e_action_result::first: return ASKBTN_YES;
    case ee_ida::e_action_result::second: return ASKBTN_NO;
    case ee_ida::e_action_result::cancelled: return ASKBTN_CANCEL;
    }
    return ASKBTN_CANCEL;
}

constexpr int widths[] = {12, 16, 24, 10, 10, 10, 10, 10, 12, 22, 22, 48, 22, 16, 16, 14};
constexpr const char* headers[] =
{
    "ELF VA", "IDB EA", "Disposition", "Entry", "Symbols", "Calls", "Frames",
    "Leaves", "Pointers", "Pointer flow", "Selector", "Reference instruction",
    "IDB relation", "Function start", "Chunk start", "IDB item"
};

std::optional<std::uint64_t> to_ea(std::uint64_t offset)
{
    if (offset > static_cast<std::uint64_t>(std::numeric_limits<qoff64_t>::max()))
    {
        return std::nullopt;
    }
    const auto address = get_fileregion_ea(static_cast<qoff64_t>(offset));
    return address == BADADDR ? std::nullopt : std::optional<std::uint64_t>(address);
}

std::optional<std::uint64_t> to_offset(std::uint64_t address)
{
    if (address >= static_cast<std::uint64_t>(BADADDR))
    {
        return std::nullopt;
    }
    const auto offset = get_fileregion_offset(static_cast<ea_t>(address));
    return offset < 0 ? std::nullopt : std::optional<std::uint64_t>(offset);
}

std::optional<std::uint8_t> read_byte(std::uint64_t address)
{
    if (address >= static_cast<std::uint64_t>(BADADDR))
    {
        return std::nullopt;
    }
    const auto ea = static_cast<ea_t>(address);
    if (!is_loaded(ea) || nbits(ea) != 8)
    {
        return std::nullopt;
    }
    return get_db_byte(ea);
}

std::optional<std::uint64_t> mapped(const ee_ida::s_candidate& candidate)
{
    return ee_ida::mapped_word(candidate, to_ea, to_offset, read_byte);
}

std::optional<std::uint64_t> optional_ea(ea_t address)
{
    return address == BADADDR ? std::nullopt : std::optional<std::uint64_t>(address);
}

ee_ida::s_database_observation observe(const ee_ida::s_candidate& candidate)
{
    const auto address = mapped(candidate);
    if (!address)
    {
        return {};
    }
    const auto ea = static_cast<ea_t>(*address);
    const auto flags = get_flags(ea);
    auto item = ee_ida::e_database_item::unknown;
    if (is_code(flags))
    {
        item = ee_ida::e_database_item::code;
    }
    else if (is_data(flags))
    {
        item = ee_ida::e_database_item::data;
    }
    else if (is_tail(flags))
    {
        item = ee_ida::e_database_item::tail;
    }
    return ee_ida::observe_database(address, optional_ea(get_func_start(ea)),
        optional_ea(get_fchunk_start(ea)), item);
}

class c_candidate_chooser final : public chooser_t
{
public:
    explicit c_candidate_chooser(ee_ida::s_scan scan)
        : chooser_t(CH_MODAL | CH_KEEP | CH_QFLT, 16, widths, headers,
                    "Emotion Engine: provisional entry candidates"),
          m_scan(std::move(scan))
    {
    }

    size_t idaapi get_count() const override
    {
        return m_scan.rows.size();
    }

    void idaapi get_row(qstrvec_t* out, int* icon, chooser_item_attrs_t*, size_t n) const override
    {
        const auto& row = m_scan.rows.at(n);
        const auto& record = row.evidence;
        out->resize(16);
        (*out)[0].sprnt("%08X", static_cast<unsigned>(record.address));
        const auto db = observe(row);
        const auto address = db.ea;
        if (address)
        {
            (*out)[1].sprnt("%llX", static_cast<unsigned long long>(*address));
        }
        else
        {
            (*out)[1] = "unverified";
        }
        (*out)[2] = ee_ida::analysis::entry_disposition_name(record.disposition).data();
        (*out)[3].sprnt("%llu", static_cast<unsigned long long>(record.elf_entries));
        (*out)[4].sprnt("%llu", static_cast<unsigned long long>(record.symbols));
        (*out)[5].sprnt("%llu", static_cast<unsigned long long>(record.calls));
        (*out)[6].sprnt("%llu", static_cast<unsigned long long>(record.frames));
        (*out)[7].sprnt("%llu", static_cast<unsigned long long>(record.leaves));
        (*out)[8].sprnt("%llu", static_cast<unsigned long long>(record.pointers));
        (*out)[9] = ee_ida::analysis::pointer_flow_evidence_name(record.pointer_flow).data();
        (*out)[10] = row.selector.c_str();
        (*out)[11] = row.instruction.c_str();
        (*out)[12] = ee_ida::relation_name(db.relation);
        (*out)[13] = "";
        (*out)[14] = "";
        if (db.function)
        {
            (*out)[13].sprnt("%llX", static_cast<unsigned long long>(*db.function));
        }
        if (db.chunk)
        {
            (*out)[14].sprnt("%llX", static_cast<unsigned long long>(*db.chunk));
        }
        (*out)[15] = ee_ida::item_name(db.item);
        if (icon != nullptr)
        {
            *icon = -1;
        }
    }

    ea_t idaapi get_ea(size_t n) const override
    {
        const auto address = mapped(m_scan.rows.at(n));
        return address ? static_cast<ea_t>(*address) : BADADDR;
    }

    const ee_ida::s_scan& scan() const
    {
        return m_scan;
    }

private:
    ee_ida::s_scan m_scan;
};

constexpr int flow_widths[] = {12, 16, 22, 18, 12, 12, 36, 72, 16, 16, 14};
constexpr const char* flow_headers[] =
{
    "ELF PC", "IDB EA", "Membership", "Boundary", "Delay parent", "Word",
    "Reference instruction", "Successors / hints", "IDB owner", "IDB chunk", "IDB item"
};

class c_flow_chooser final : public chooser_t
{
public:
    explicit c_flow_chooser(const ee_ida::s_flow_report& report)
        : chooser_t(CH_MODAL | CH_KEEP | CH_QFLT, 11, flow_widths, flow_headers,
            "Emotion Engine: candidate control flow"), m_report(report)
    {
    }

    size_t idaapi get_count() const override
    {
        return m_report.rows.size();
    }

    void idaapi get_row(qstrvec_t* out, int* icon, chooser_item_attrs_t*, size_t n) const override
    {
        const auto& row = m_report.rows.at(n);
        const auto& evidence = row.candidate.evidence;
        out->resize(11);
        (*out)[0].sprnt("%08X", static_cast<unsigned>(evidence.address));
        const auto ea = mapped(row.candidate);
        (*out)[1] = "unverified";
        if (ea)
        {
            (*out)[1].sprnt("%llX", static_cast<unsigned long long>(*ea));
        }
        (*out)[2] = row.membership.c_str();
        (*out)[3] = row.boundary.c_str();
        (*out)[4] = "";
        if (row.parent)
        {
            (*out)[4].sprnt("%08X", static_cast<unsigned>(*row.parent));
        }
        (*out)[5] = "";
        if (evidence.first_word)
        {
            (*out)[5].sprnt("%08X", static_cast<unsigned>(*evidence.first_word));
        }
        (*out)[6] = row.candidate.instruction.c_str();
        (*out)[7] = row.edges.c_str();
        const auto db = observe(row.candidate);
        (*out)[8] = "";
        (*out)[9] = "";
        if (db.function)
        {
            (*out)[8].sprnt("%llX", static_cast<unsigned long long>(*db.function));
        }
        if (db.chunk)
        {
            (*out)[9].sprnt("%llX", static_cast<unsigned long long>(*db.chunk));
        }
        (*out)[10] = ee_ida::item_name(db.item);
        if (icon != nullptr)
        {
            *icon = -1;
        }
    }

    ea_t idaapi get_ea(size_t n) const override
    {
        const auto address = mapped(m_report.rows.at(n).candidate);
        return address ? static_cast<ea_t>(*address) : BADADDR;
    }

private:
    const ee_ida::s_flow_report& m_report;
};

constexpr int boundary_widths[] = {16, 16, 16, 14, 16, 24};
constexpr const char* boundary_headers[] =
{
    "IDA function", "Entry chunk end", "Entry chunk bytes", "At entry",
    "Interior entries", "Corroborated interior"
};

class c_boundary_chooser final : public chooser_t
{
public:
    explicit c_boundary_chooser(const ee_ida::s_boundary_inventory& inventory)
        : chooser_t(CH_MODAL | CH_KEEP | CH_QFLT, 6, boundary_widths, boundary_headers,
            "Emotion Engine: observed function boundary conflicts"), m_inventory(inventory)
    {
    }

    size_t idaapi get_count() const override
    {
        return m_inventory.groups.size();
    }

    void idaapi get_row(qstrvec_t* out, int* icon, chooser_item_attrs_t*, size_t n) const override
    {
        const auto& group = m_inventory.groups.at(n);
        out->resize(6);
        (*out)[0].sprnt("%llX", static_cast<unsigned long long>(group.owner));
        (*out)[1] = "unavailable";
        (*out)[2] = "";
        func_entry_info_t info;
        if (get_func_entry_info(&info, static_cast<ea_t>(group.owner)) &&
            info.start_ea == group.owner && info.end_ea >= info.start_ea)
        {
            (*out)[1].sprnt("%llX", static_cast<unsigned long long>(info.end_ea));
            (*out)[2].sprnt("%llu", static_cast<unsigned long long>(info.end_ea - info.start_ea));
        }
        (*out)[3].sprnt("%llu", static_cast<unsigned long long>(group.entry));
        (*out)[4].sprnt("%llu", static_cast<unsigned long long>(group.interior));
        (*out)[5].sprnt("%llu", static_cast<unsigned long long>(group.corroborated_interior));
        if (icon != nullptr)
        {
            *icon = -1;
        }
    }

private:
    const ee_ida::s_boundary_inventory& m_inventory;
};

constexpr int replacement_widths[] = {12, 16, 16, 16, 16, 12, 10, 10, 10, 10, 10, 10, 10, 10, 26};
constexpr const char* replacement_headers[] =
{
    "ELF entry", "IDB entry", "IDA owner", "Linked first", "Linked end",
    "Intervals", "Ordinary", "Delay", "Overlap", "Entry", "Symbols",
    "Calls", "Frames", "Pointers", "Observation"
};

class c_replacement_chooser final : public chooser_t
{
public:
    c_replacement_chooser(const ee_ida::s_replacement_plan& plan,
        const ee_ida::s_scan& scan, const ee_ida::s_owner_group& group)
        : chooser_t(CH_MODAL | CH_KEEP | CH_QFLT, 15, replacement_widths,
            replacement_headers, "Emotion Engine: provisional replacement ranges"),
          m_plan(plan), m_scan(scan), m_group(group)
    {
    }

    size_t idaapi get_count() const override
    {
        return m_plan.candidates.size();
    }

    void idaapi get_row(qstrvec_t* out, int* icon, chooser_item_attrs_t*, size_t n) const override
    {
        const auto& row = m_plan.candidates.at(n);
        const auto& evidence = m_scan.rows.at(m_group.members.at(n)).evidence;
        out->resize(15);
        (*out)[0].sprnt("%08X", static_cast<unsigned>(row.entry));
        (*out)[1] = "unverified";
        if (row.idb_entry)
        {
            (*out)[1].sprnt("%llX", static_cast<unsigned long long>(*row.idb_entry));
        }
        (*out)[2].sprnt("%llX", static_cast<unsigned long long>(m_plan.owner));
        (*out)[3] = "";
        (*out)[4] = "";
        if (!row.linked_ranges.empty())
        {
            (*out)[3].sprnt("%llX", static_cast<unsigned long long>(row.linked_ranges.front().begin));
            (*out)[4].sprnt("%llX", static_cast<unsigned long long>(row.linked_ranges.back().end));
        }
        (*out)[5].sprnt("%llu", static_cast<unsigned long long>(row.linked_ranges.size()));
        (*out)[6].sprnt("%llu", static_cast<unsigned long long>(row.ordinary));
        (*out)[7].sprnt("%llu", static_cast<unsigned long long>(row.delays));
        (*out)[8].sprnt("%llu", static_cast<unsigned long long>(row.overlap));
        (*out)[9].sprnt("%llu", static_cast<unsigned long long>(evidence.elf_entries));
        (*out)[10].sprnt("%llu", static_cast<unsigned long long>(evidence.symbols));
        (*out)[11].sprnt("%llu", static_cast<unsigned long long>(evidence.calls));
        (*out)[12].sprnt("%llu", static_cast<unsigned long long>(evidence.frames));
        (*out)[13].sprnt("%llu", static_cast<unsigned long long>(evidence.pointers));
        (*out)[14] = row.changed_owner ? "ownership changed" :
            row.walk_error ? "walk refused" :
            ee_ida::provisional_contiguous(row) ? "provisional contiguous" : "review required";
        if (icon != nullptr)
        {
            *icon = -1;
        }
    }

private:
    const ee_ida::s_replacement_plan& m_plan;
    const ee_ida::s_scan& m_scan;
    const ee_ida::s_owner_group& m_group;
};

std::optional<ee_ida::e_database_item> classify_gap_word(std::uint64_t address)
{
    if (address >= static_cast<std::uint64_t>(BADADDR) ||
        !is_loaded(static_cast<ea_t>(address)))
    {
        return std::nullopt;
    }
    const auto flags = get_flags(static_cast<ea_t>(address));
    using enum ee_ida::e_database_item;
    if (is_code(flags))
    {
        return code;
    }
    if (is_data(flags))
    {
        return data;
    }
    if (is_tail(flags))
    {
        return tail;
    }
    return unknown;
}

std::optional<std::vector<ee_ida::s_observed_chunk>> observe_owner_chunks(
    std::uint64_t owner, ee_ida::s_idb_range entry)
{
    if (owner >= static_cast<std::uint64_t>(BADADDR))
    {
        return std::nullopt;
    }
    function_tail_iterator_t iterator;
    if (!iterator.set(static_cast<ea_t>(owner)))
    {
        return std::nullopt;
    }
    std::vector<ee_ida::s_observed_chunk> chunks;
    chunks.push_back({entry, true, {owner}, owner});
    std::size_t referers = 1;
    for (bool valid = iterator.first(); valid; valid = iterator.next())
    {
        if (chunks.size() >= ee_ida::max_owner_chunks)
        {
            return std::nullopt;
        }
        range_t bounds;
        iterator.chunk(&bounds);
        func_tail_info_t tail;
        if (!get_func_tail_info(&tail, bounds.start_ea) ||
            tail.start_ea != bounds.start_ea || tail.end_ea != bounds.end_ea ||
            tail.get_owner() == BADADDR)
        {
            return std::nullopt;
        }
        const auto count = get_tail_referer_qty(bounds.start_ea);
        if (count == 0 || count > ee_ida::max_tail_referers - referers ||
            tail.get_refqty() < 0 || count != static_cast<size_t>(tail.get_refqty()))
        {
            return std::nullopt;
        }
        ee_ida::s_observed_chunk chunk{{bounds.start_ea, bounds.end_ea}, false, {},
            static_cast<std::uint64_t>(tail.get_owner())};
        for (size_t i = 0; i < count; ++i)
        {
            const auto parent = get_tail_referer(bounds.start_ea, i);
            if (parent == BADADDR)
            {
                return std::nullopt;
            }
            chunk.owners.push_back(parent);
        }
        referers += count;
        chunks.push_back(std::move(chunk));
    }
    return chunks;
}

ee_ida::s_word_metadata observe_owner_word(std::uint64_t address)
{
    ee_ida::s_word_metadata result{};
    if (address >= static_cast<std::uint64_t>(BADADDR) - 3u)
    {
        return result;
    }
    const auto ea = static_cast<ea_t>(address);
    result.loaded = true;
    for (unsigned i = 0; i < 4u; ++i)
    {
        result.loaded = result.loaded && is_loaded(ea + i) && nbits(ea + i) == 8;
    }
    const auto flags = get_flags(ea);
    result.code_word = result.loaded && is_code(flags) && get_item_head(ea) == ea &&
        get_item_size(ea) == 4u;
    segment_info_t segment;
    result.executable = get_segment_info(&segment, ea) &&
        (segment.get_perm() & SEGPERM_EXEC) != 0 && segment.end_ea >= ea + 4u;
    result.user_name = has_user_name(flags);
    tinfo_t type;
    result.typed = get_tinfo(&type, ea);
    qstring comment;
    result.comment = get_cmt(&comment, ea, false) > 0 || get_cmt(&comment, ea, true) > 0;
    return result;
}

std::optional<ee_ida::s_frame_inventory> observe_frame_inventory(std::uint64_t owner)
{
    if (!auto_is_ok() || owner >= static_cast<std::uint64_t>(BADADDR))
    {
        return std::nullopt;
    }
    const auto ea = static_cast<ea_t>(owner);
    func_entry_info_t info;
    if (!get_func_entry_info(&info, ea) || info.start_ea != ea)
    {
        return std::nullopt;
    }
    ee_ida::s_frame_inventory result{};
    result.owner = owner;
    result.locals = info.get_frsize();
    result.saved = info.get_frregs();
    result.purged_args = info.get_argsize();
    result.frame_pointer_delta = info.get_fpd();
    if (info.get_frame_id() != BADNODE)
    {
        result.frame_id = info.get_frame_id();
        tinfo_t frame_type;
        udt_type_data_t members;
        if (!get_func_frame_ea(&frame_type, ea) || !frame_type.get_udt_details(&members) ||
            members.size() > ee_ida::max_frame_inventory_rows)
        {
            return std::nullopt;
        }
        result.total_bytes = members.total_size;
        qtype type, fields, comments;
        if (!frame_type.serialize(&type, &fields, &comments, 0))
        {
            return std::nullopt;
        }
        const auto copy = [](const qtype& data)
        {
            return data.empty() ? std::string{} :
                std::string(reinterpret_cast<const char*>(data.begin()), data.size());
        };
        result.frame_type = copy(type);
        result.fields = copy(fields);
        result.field_comments = copy(comments);
        constexpr frame_part_t parts[] = {FPC_LVARS, FPC_SAVREGS, FPC_RETADDR, FPC_ARGS};
        for (std::size_t i = 0; i < result.parts.size(); ++i)
        {
            range_t bounds;
            if (!get_frame_part_ea(&bounds, ea, parts[i]))
            {
                return std::nullopt;
            }
            result.parts[i] = {bounds.start_ea, bounds.end_ea};
        }
        for (const auto& member : members)
        {
            result.members.push_back({member.offset, member.size, member.tafld_bits,
                member.name.c_str(), member.cmt.c_str(), member.is_gap(),
                member.is_retaddr(), member.is_savregs()});
        }
    }
    const auto point_count = get_func_stkpnt_qty(ea);
    const auto regvar_count = get_func_regvar_qty(ea);
    const auto label_count = get_func_llabel_qty(ea);
    const auto remaining = ee_ida::max_frame_inventory_rows - result.members.size();
    if (point_count > remaining || regvar_count > remaining - point_count ||
        label_count > remaining - point_count - regvar_count)
    {
        return std::nullopt;
    }
    stkpnts_t points;
    regvars_t regvars;
    llabels_t labels;
    if ((point_count != 0 && !get_func_stkpnts(&points, ea)) || points.size() != point_count ||
        (regvar_count != 0 && !get_func_regvars(&regvars, ea)) || regvars.size() != regvar_count ||
        (label_count != 0 && !get_func_llabels(&labels, ea)) || labels.size() != label_count)
    {
        return std::nullopt;
    }
    for (const auto& point : points)
    {
        result.points.push_back({point.ea, static_cast<std::int64_t>(point.spd)});
    }
    std::sort(result.points.begin(), result.points.end(),
        [](const auto& a, const auto& b) { return a.ea < b.ea; });
    for (const auto& variable : regvars)
    {
        result.regvars.push_back({{variable.start_ea, variable.end_ea},
            variable.canon ? variable.canon : "", variable.user ? variable.user : "",
            variable.cmt ? variable.cmt : ""});
    }
    for (const auto& label : labels)
    {
        result.labels.push_back({label.ea, label.name.c_str()});
    }
    std::sort(result.labels.begin(), result.labels.end(),
        [](const auto& a, const auto& b) { return a.ea < b.ea; });
    if (!auto_is_ok() || get_func_stkpnt_qty(ea) != point_count ||
        get_func_regvar_qty(ea) != regvar_count || get_func_llabel_qty(ea) != label_count)
    {
        return std::nullopt;
    }
    return result;
}

void report_frame_inventory(const ee_ida::s_owner_coverage& coverage, std::uint64_t owner)
{
    const auto frame = observe_frame_inventory(owner);
    if (!frame)
    {
        msg("EE frame inventory unavailable; frame preservation unqualified.\n");
        return;
    }
    const auto status = ee_ida::validate_frame_inventory(*frame, coverage);
    if (status != ee_ida::e_frame_inventory_status::observed)
    {
        msg("EE frame inventory refused (%d); frame preservation unqualified.\n", static_cast<int>(status));
        return;
    }
    msg("EE frame observations: frame=%d bytes=%llu local=%llu saved=%llu purged-args=%llu "
        "fp-delta=%llu members=%llu SP points=%llu register variables=%llu local labels=%llu. "
        "IDA metadata, not ABI or guest stack proof.\n",
        static_cast<int>(frame->frame_id.has_value()),
        static_cast<unsigned long long>(frame->total_bytes),
        static_cast<unsigned long long>(frame->locals),
        static_cast<unsigned long long>(frame->saved),
        static_cast<unsigned long long>(frame->purged_args),
        static_cast<unsigned long long>(frame->frame_pointer_delta),
        static_cast<unsigned long long>(frame->members.size()),
        static_cast<unsigned long long>(frame->points.size()),
        static_cast<unsigned long long>(frame->regvars.size()),
        static_cast<unsigned long long>(frame->labels.size()));
    constexpr const char* names[] = {"locals", "saved", "return address", "arguments"};
    if (frame->frame_id)
    {
        for (std::size_t i = 0; i < frame->parts.size(); ++i)
        {
            msg("  frame %s offsets [%llu, %llu) bytes\n", names[i],
                static_cast<unsigned long long>(frame->parts[i].begin),
                static_cast<unsigned long long>(frame->parts[i].end));
        }
    }
    std::size_t budget = 128;
    for (const auto& member : frame->members)
    {
        if (budget == 0)
        {
            break;
        }
        --budget;
        msg("  member %s offset=%llu size=%llu bits gap=%d return=%d saved=%d\n",
            member.name.c_str(), static_cast<unsigned long long>(member.offset_bits),
            static_cast<unsigned long long>(member.size_bits), static_cast<int>(member.gap),
            static_cast<int>(member.return_address), static_cast<int>(member.saved_registers));
    }
    for (const auto& point : frame->points)
    {
        if (budget == 0)
        {
            break;
        }
        --budget;
        msg("  SP point %llX cumulative delta=%lld\n",
            static_cast<unsigned long long>(point.ea), static_cast<long long>(point.cumulative_delta));
    }
    for (const auto& variable : frame->regvars)
    {
        if (budget == 0)
        {
            break;
        }
        --budget;
        msg("  register variable [%llX, %llX) %s -> %s\n",
            static_cast<unsigned long long>(variable.range.begin),
            static_cast<unsigned long long>(variable.range.end),
            variable.canonical.c_str(), variable.user.c_str());
    }
    for (const auto& label : frame->labels)
    {
        if (budget == 0)
        {
            break;
        }
        --budget;
        msg("  local label %llX %s\n", static_cast<unsigned long long>(label.ea), label.name.c_str());
    }
    const auto total = frame->members.size() + frame->points.size() +
        frame->regvars.size() + frame->labels.size();
    if (total > 128)
    {
        msg("  %llu frame observation rows omitted.\n", static_cast<unsigned long long>(total - 128));
    }
}

void report_owner_metadata(const ee_ida::s_owner_coverage& coverage, std::uint64_t owner)
{
    const auto xrefs = [](std::uint64_t address, bool incoming, const auto& visit)
    {
        xrefblk_t ref;
        const auto ea = static_cast<ea_t>(address);
        for (bool valid = incoming ? ref.first_to(ea, XREF_FLOW) : ref.first_from(ea, XREF_FLOW);
            valid; valid = incoming ? ref.next_to() : ref.next_from())
        {
            if (!visit(ee_ida::s_metadata_xref{ref.from, ref.to, ref.iscode, ref.user, ref.type}))
            {
                return false;
            }
        }
        return true;
    };
    const auto state = ee_ida::inspect_owner_metadata(coverage, auto_is_ok(), observe_owner_word, xrefs);
    func_entry_info_t info;
    if (get_func_entry_info(&info, static_cast<ea_t>(owner), GFI_ALL) && info.start_ea == owner)
    {
        msg("EE owner metadata: name=%s flags=%llX frame=%llX local=%llu saved=%u args=%llu "
            "comment=%d repeatable=%d.\n",
            info.get_name(), static_cast<unsigned long long>(info.get_flags()),
            static_cast<unsigned long long>(info.get_frame_id()),
            static_cast<unsigned long long>(info.get_frsize()),
            static_cast<unsigned>(info.get_frregs()),
            static_cast<unsigned long long>(info.get_argsize()),
            static_cast<int>(info.get_cmt()[0] != '\0'),
            static_cast<int>(info.get_cmt_rpt()[0] != '\0'));
    }
    else
    {
        msg("EE owner entry metadata unavailable.\n");
    }
    msg("EE metadata word starts: examined=%llu unexamined=%llu unloaded=%llu "
        "not-four-byte-code=%llu non-executable=%llu user-names=%llu typed=%llu comments=%llu. "
        "Auto-analysis idle at start/end=%d/%d.\n",
        static_cast<unsigned long long>(state.examined),
        static_cast<unsigned long long>(state.unexamined),
        static_cast<unsigned long long>(state.unloaded),
        static_cast<unsigned long long>(state.non_code),
        static_cast<unsigned long long>(state.non_executable),
        static_cast<unsigned long long>(state.names),
        static_cast<unsigned long long>(state.types),
        static_cast<unsigned long long>(state.comments),
        static_cast<int>(state.analysis_idle), static_cast<int>(auto_is_ok()));
    msg("EE xref visits: incoming=%llu outgoing=%llu external-in=%llu external-out=%llu "
        "data-in=%llu data-out=%llu user=%llu enumeration-complete=%d. "
        "Word starts only; directions counted separately.\n",
        static_cast<unsigned long long>(state.incoming),
        static_cast<unsigned long long>(state.outgoing),
        static_cast<unsigned long long>(state.external_incoming),
        static_cast<unsigned long long>(state.external_outgoing),
        static_cast<unsigned long long>(state.incoming_data),
        static_cast<unsigned long long>(state.outgoing_data),
        static_cast<unsigned long long>(state.user_xrefs),
        static_cast<int>(state.xrefs_complete && state.unexamined == 0));
    for (const auto ea : state.metadata_samples)
    {
        msg("    metadata observed at %llX\n", static_cast<unsigned long long>(ea));
    }
}

void report_data_gap_metadata(const ee_ida::s_data_gap_report& inventory,
    const ee_ida::s_owner_coverage& coverage, const ee_ida::s_replacement_plan& plan,
    std::span<const std::uint8_t> bytes);

ee_ida::s_data_gap_report observe_data_gap_inventory(const ee_ida::s_owner_coverage& coverage,
    std::span<const std::uint8_t> bytes)
{
    const auto observe_data_byte = [&](std::uint64_t address)
        -> std::optional<ee_ida::s_data_gap_byte>
    {
        if (address >= static_cast<std::uint64_t>(BADADDR))
        {
            return std::nullopt;
        }
        const auto ea = static_cast<ea_t>(address);
        const auto head = get_item_head(ea);
        if (head == BADADDR)
        {
            return std::nullopt;
        }
        ee_ida::s_data_gap_byte result{};
        result.head = head;
        result.size = get_item_size(head);
        result.value = read_byte(address);
        result.offset = to_offset(address);
        result.owner = optional_ea(get_func_start(ea));
        result.chunk = optional_ea(get_fchunk_start(ea));
        result.data_head = ea == head && is_data(get_flags(head));
        result.data_member = is_data(get_flags(head)) &&
            (ea == head || is_tail(get_flags(ea)));
        result.original_match = result.value && result.offset &&
            *result.offset < bytes.size() &&
            to_ea(*result.offset) == address && bytes[static_cast<std::size_t>(*result.offset)] == *result.value;
        return result;
    };
    return ee_ida::inspect_data_gap_items(coverage, observe_data_byte);
}

void report_owner_chunks(const ee_ida::s_replacement_plan& plan, std::span<const std::uint8_t> bytes)
{
    const auto chunks = observe_owner_chunks(plan.owner, plan.entry_chunk);
    if (!chunks)
    {
        msg("EE full owner inventory unavailable: chunk/referer snapshot refused.\n");
        return;
    }
    const auto coverage = ee_ida::inspect_owner_coverage(plan, *chunks);
    if (!coverage)
    {
        msg("EE full owner coverage refused (%d). Entry-chunk inventory only.\n",
            static_cast<int>(coverage.error()));
        return;
    }
    msg("EE all observed owner chunks: %llu chunks, %llu bytes, %llu covered, "
        "%llu uncovered, %llu shared chunks (%llu shared bytes, %llu covered). "
        "Coverage is mapped-word union, not exclusive ownership.\n",
        static_cast<unsigned long long>(coverage->chunks.size()),
        static_cast<unsigned long long>(coverage->bytes),
        static_cast<unsigned long long>(coverage->covered),
        static_cast<unsigned long long>(coverage->bytes - coverage->covered),
        static_cast<unsigned long long>(coverage->shared_chunks),
        static_cast<unsigned long long>(coverage->shared_bytes),
        static_cast<unsigned long long>(coverage->shared_covered));
    for (const auto& row : coverage->chunks)
    {
        msg("  %s [%llX, %llX) covered=%llu gaps=%llu primary=%llX parents=%llu\n",
            row.chunk.entry ? "entry" : "tail",
            static_cast<unsigned long long>(row.chunk.range.begin),
            static_cast<unsigned long long>(row.chunk.range.end),
            static_cast<unsigned long long>(row.covered),
            static_cast<unsigned long long>(row.gaps.size()),
            static_cast<unsigned long long>(*row.chunk.primary),
            static_cast<unsigned long long>(row.chunk.owners.size()));
        for (const auto parent : row.chunk.owners)
        {
            msg("    parent %llX\n", static_cast<unsigned long long>(parent));
        }
    }
    report_owner_metadata(*coverage, plan.owner);
    report_frame_inventory(*coverage, plan.owner);
    const auto data = observe_data_gap_inventory(*coverage, bytes);
    msg("EE embedded data inventory: %llu observations, %llu byte visits, budget complete=%d. "
        "No detachment or xref preservation authorization.\n",
        static_cast<unsigned long long>(data.items.size()),
        static_cast<unsigned long long>(data.examined_bytes), static_cast<int>(data.complete));
    const auto limit = std::min(data.items.size(), std::size_t{128});
    for (std::size_t i = 0; i < limit; ++i)
    {
        const auto& item = data.items[i];
        msg("  data candidate IDB [%llX, %llX): %s\n",
            static_cast<unsigned long long>(item.range.begin),
            static_cast<unsigned long long>(item.range.end), ee_ida::data_gap_status_name(item.status));
    }
    if (limit < data.items.size())
    {
        msg("  %llu data observations omitted from output.\n",
            static_cast<unsigned long long>(data.items.size() - limit));
    }
    report_data_gap_metadata(data, *coverage, plan, bytes);
}

std::optional<ee_ida::s_snapshot_word> observe_snapshot_word(std::uint64_t address)
{
    if (address >= static_cast<std::uint64_t>(BADADDR) - 3u)
    {
        return std::nullopt;
    }
    ee_ida::s_snapshot_word result{};
    result.ea = address;
    const auto ea = static_cast<ea_t>(address);
    result.item_head = get_item_head(ea);
    result.item_size = get_item_size(ea);
    result.code_word = is_code(get_flags(ea));
    for (unsigned i = 0; i < 4u; ++i)
    {
        result.bytes[i] = read_byte(ea + i);
        result.offsets[i] = to_offset(ea + i);
        result.flags[i] = get_flags(ea + i);
        result.owners[i] = get_func_start(ea + i);
        result.chunks[i] = get_fchunk_start(ea + i);
    }
    segment_info_t segment;
    if (get_segment_info(&segment, ea))
    {
        result.segment = ee_ida::s_idb_range{segment.start_ea, segment.end_ea};
        result.permissions = segment.get_perm();
        result.executable = (result.permissions & SEGPERM_EXEC) != 0;
    }
    qstring value;
    if (get_ea_name(&value, ea, GN_NOT_DUMMY) > 0)
    {
        result.name = value.c_str();
    }
    value.clear();
    if (get_cmt(&value, ea, false) > 0)
    {
        result.comment = value.c_str();
    }
    value.clear();
    if (get_cmt(&value, ea, true) > 0)
    {
        result.repeatable = value.c_str();
    }
    tinfo_t type;
    result.typed = get_tinfo(&type, ea);
    if (result.typed)
    {
        qtype serialized, fields, comments;
        if (!type.serialize(&serialized, &fields, &comments, 0))
        {
            return std::nullopt;
        }
        const auto copy = [](const qtype& data)
        {
            return data.empty() ? std::string{} :
                std::string(reinterpret_cast<const char*>(data.begin()), data.size());
        };
        result.type = copy(serialized);
        result.fields = copy(fields);
        result.field_comments = copy(comments);
    }
    return result;
}

std::expected<ee_ida::s_data_gap_snapshot, ee_ida::e_snapshot_error>
observe_data_gap_snapshot(const ee_ida::s_data_gap_report& inventory, std::span<const std::uint8_t> bytes)
{
    const auto observe = [&](std::uint64_t address, ee_ida::s_idb_range range)
        -> std::optional<ee_ida::s_data_snapshot_byte>
    {
        if (address >= static_cast<std::uint64_t>(BADADDR))
        {
            return std::nullopt;
        }
        const auto ea = static_cast<ea_t>(address);
        const auto head = get_item_head(ea);
        if (head != range.begin || !is_data(get_flags(head)) ||
            get_item_size(head) != range.end - range.begin ||
            (ea != head && !is_tail(get_flags(ea))))
        {
            return std::nullopt;
        }
        const auto state = observe_snapshot_word(address);
        if (!state || !state->bytes[0] || !state->offsets[0] ||
            to_ea(*state->offsets[0]) != address || *state->offsets[0] >= bytes.size() ||
            bytes[static_cast<std::size_t>(*state->offsets[0])] != *state->bytes[0])
        {
            return std::nullopt;
        }
        ee_ida::s_data_snapshot_byte result{};
        result.ea = address;
        result.flags = state->flags[0];
        result.value = *state->bytes[0];
        result.offset = *state->offsets[0];
        result.typed = state->typed;
        result.name = state->name;
        result.comment = state->comment;
        result.repeatable = state->repeatable;
        result.type = state->type;
        result.fields = state->fields;
        result.field_comments = state->field_comments;
        return result;
    };
    const auto xrefs = [](std::uint64_t address, bool incoming, const auto& visit)
    {
        xrefblk_t ref;
        const auto ea = static_cast<ea_t>(address);
        for (bool valid = incoming ? ref.first_to(ea, XREF_FLOW) : ref.first_from(ea, XREF_FLOW);
            valid; valid = incoming ? ref.next_to() : ref.next_from())
        {
            if (!visit(ee_ida::s_metadata_xref{ref.from, ref.to, ref.iscode, ref.user, ref.type}))
            {
                return false;
            }
        }
        return true;
    };
    return ee_ida::capture_data_gap_snapshot(inventory, observe, xrefs,
        [] { return auto_is_ok(); });
}

void report_data_gap_metadata(const ee_ida::s_data_gap_report& inventory,
    const ee_ida::s_owner_coverage& coverage, const ee_ida::s_replacement_plan& plan,
    std::span<const std::uint8_t> bytes)
{
    const auto snapshot = observe_data_gap_snapshot(inventory, bytes);
    if (!snapshot)
    {
        msg("EE data metadata snapshot refused (%d); no preservation claim.\n",
            static_cast<int>(snapshot.error()));
        return;
    }
    const auto partition = ee_ida::partition_walk_chunks(plan);
    if (partition)
    {
        const auto policy = ee_ida::review_data_preservation_scope(coverage, *partition, *snapshot);
        msg("EE data preservation scope: %s.\n", ee_ida::data_preservation_review_name(policy));
    }
    else
    {
        msg("EE data preservation scope unavailable: complete candidate partition required.\n");
    }
    std::size_t interior_metadata = 0, code_refs = 0, user_refs = 0;
    for (const auto& item : snapshot->items)
    {
        for (const auto& byte : item.bytes)
        {
            if (byte.ea != item.range.begin &&
                (!byte.name.empty() || !byte.comment.empty() || !byte.repeatable.empty() || byte.typed))
            {
                ++interior_metadata;
            }
        }
    }
    for (const auto& reference : snapshot->references)
    {
        code_refs += reference.code ? 1u : 0u;
        user_refs += reference.user ? 1u : 0u;
    }
    msg("EE data metadata: items=%llu skipped=%llu inventory complete=%d "
        "interior metadata bytes=%llu directional xrefs=%llu code=%llu user=%llu. "
        "Exact scoped observations only.\n",
        static_cast<unsigned long long>(snapshot->items.size()),
        static_cast<unsigned long long>(snapshot->skipped_items),
        static_cast<int>(snapshot->inventory_complete),
        static_cast<unsigned long long>(interior_metadata),
        static_cast<unsigned long long>(snapshot->references.size()),
        static_cast<unsigned long long>(code_refs),
        static_cast<unsigned long long>(user_refs));
    const auto limit = std::min(snapshot->references.size(), std::size_t{128});
    for (std::size_t i = 0; i < limit; ++i)
    {
        const auto& reference = snapshot->references[i];
        msg("  %s %llX -> %llX type=%u code=%d user=%d\n",
            reference.incoming ? "incoming" : "outgoing",
            static_cast<unsigned long long>(reference.from),
            static_cast<unsigned long long>(reference.to), reference.type,
            static_cast<int>(reference.code), static_cast<int>(reference.user));
    }
    if (limit < snapshot->references.size())
    {
        msg("  %llu data reference rows omitted.\n",
            static_cast<unsigned long long>(snapshot->references.size() - limit));
    }
}

std::expected<ee_ida::s_reconstruction_snapshot, ee_ida::e_snapshot_error>
capture_current_snapshot(const ee_ida::s_replacement_plan& plan)
{
    using enum ee_ida::e_snapshot_error;
    if (!auto_is_ok())
    {
        return std::unexpected(analysis_busy);
    }
    func_entry_info_t info;
    if (!get_func_entry_info(&info, static_cast<ea_t>(plan.owner), GFI_ALL) ||
        info.start_ea != plan.owner)
    {
        return std::unexpected(unavailable);
    }
    // Re-observe the current entry range instead of trusting the preview.
    ee_ida::s_replacement_plan current{};
    current.owner = plan.owner;
    current.entry_chunk = {info.start_ea, info.end_ea};
    const auto chunks = observe_owner_chunks(current.owner, current.entry_chunk);
    if (!chunks)
    {
        return std::unexpected(unavailable);
    }
    const auto coverage = ee_ida::inspect_owner_coverage(current, *chunks);
    if (!coverage)
    {
        return std::unexpected(unavailable);
    }
    ee_ida::s_reconstruction_snapshot seed{};
    seed.owner = current.owner;
    seed.input_size = retrieve_input_file_size();
    if (!retrieve_input_file_sha256(seed.digest.data()) ||
        std::all_of(seed.digest.begin(), seed.digest.end(), [](auto byte) { return byte == 0; }))
    {
        return std::unexpected(unavailable);
    }
    seed.entry.properties = {info.get_flags(), info.get_frame_id(), info.get_frsize(),
        info.get_frregs(), info.get_argsize(), info.get_fpd(), info.get_color()};
    seed.entry.name = info.get_name();
    seed.entry.comment = info.get_cmt();
    seed.entry.repeatable = info.get_cmt_rpt();
    const auto xrefs = [](std::uint64_t address, bool incoming, const auto& visit)
    {
        xrefblk_t ref;
        const auto ea = static_cast<ea_t>(address);
        for (bool valid = incoming ? ref.first_to(ea, XREF_FLOW) : ref.first_from(ea, XREF_FLOW);
            valid; valid = incoming ? ref.next_to() : ref.next_from())
        {
            if (!visit(ee_ida::s_metadata_xref{ref.from, ref.to, ref.iscode, ref.user, ref.type}))
            {
                return false;
            }
        }
        return true;
    };
    return ee_ida::capture_snapshot(*coverage, std::move(seed), observe_snapshot_word,
        xrefs, [] { return auto_is_ok(); });
}

class c_boundary_observer
{
public:
    ee_ida::s_boundary_observation operator()(const ee_ida::s_candidate& candidate)
    {
        const auto db = observe(candidate);
        auto result = ee_ida::boundary_observation(db);
        if (!db.ea || !db.function || !db.chunk || db.chunk == db.function)
        {
            return result;
        }
        const auto key = *db.chunk;
        auto found = m_cache.find(key);
        if (found == m_cache.end())
        {
            if (m_cache.size() >= ee_ida::max_owner_chunks)
            {
                result.complete = false;
                return result;
            }
            std::vector<std::uint64_t> parents;
            func_tail_info_t info;
            if (get_func_tail_info(&info, static_cast<ea_t>(key)) &&
                info.start_ea == key && info.get_owner() == *db.function &&
                info.get_refqty() > 0)
            {
                const auto count = get_tail_referer_qty(static_cast<ea_t>(key));
                if (count == static_cast<size_t>(info.get_refqty()) &&
                    count <= ee_ida::max_tail_referers - m_referers)
                {
                    m_referers += count;
                    for (size_t i = 0; i < count; ++i)
                    {
                        const auto parent = get_tail_referer(static_cast<ea_t>(key), i);
                        if (parent == BADADDR)
                        {
                            parents.clear();
                            break;
                        }
                        parents.push_back(parent);
                    }
                    std::sort(parents.begin(), parents.end());
                    if (std::adjacent_find(parents.begin(), parents.end()) != parents.end() ||
                        !std::binary_search(parents.begin(), parents.end(), *db.function))
                    {
                        parents.clear();
                    }
                }
            }
            found = m_cache.emplace(key, std::move(parents)).first;
        }
        result.parents = found->second;
        result.complete = !result.parents.empty() &&
            std::binary_search(result.parents.begin(), result.parents.end(), *db.function);
        return result;
    }

private:
    std::map<std::uint64_t, std::vector<std::uint64_t>> m_cache;
    std::size_t m_referers = 0;
};

// Initial live policy: refuse known metadata that cannot yet be preserved.
inline constexpr std::uint64_t reconstruction_analysis_flags =
    FUNC_NORET_PENDING | FUNC_SP_READY | FUNC_PROLOG_OK;

bool has_interior_metadata(std::uint64_t address)
{
    const auto ea = static_cast<ea_t>(address);
    qstring comment;
    tinfo_t type;
    xrefblk_t ref;
    return has_any_name(get_flags(ea)) || get_tinfo(&type, ea) ||
        get_cmt(&comment, ea, false) > 0 || get_cmt(&comment, ea, true) > 0 ||
        ref.first_to(ea, XREF_FLOW) || ref.first_from(ea, XREF_FLOW);
}

bool reconstruction_metadata_allowed(const ee_ida::s_reconstruction_snapshot& snapshot,
    bool separate_data_scope = false)
{
    const auto refusal = ee_ida::inspect_preservation_policy(snapshot,
        reconstruction_analysis_flags, BADNODE, DEFCOLOR, has_interior_metadata, separate_data_scope);
    if (refusal)
    {
        msg("EE reconstruction metadata refusal at %llX: %s.\n",
            static_cast<unsigned long long>(refusal->ea),
            ee_ida::preservation_refusal_name(refusal->reason));
    }
    return !refusal;
}

std::optional<std::vector<ee_ida::s_idb_range>> observe_unrelated_entries(
    ee_ida::s_idb_range original)
{
    const auto count = get_func_qty();
    if (count > ee_ida::max_reconstruction_functions)
    {
        return std::nullopt;
    }
    std::vector<ee_ida::s_idb_range> entries;
    entries.reserve(count);
    for (size_t i = 0; i < count; ++i)
    {
        func_entry_info_t info;
        if (!get_func_entry_info_by_num(&info, i))
        {
            return std::nullopt;
        }
        entries.push_back({info.start_ea, info.end_ea});
    }
    if (get_func_qty() != count)
    {
        return std::nullopt;
    }
    return ee_ida::unrelated_entries(std::move(entries), original);
}

std::optional<std::vector<ee_ida::s_snapshot_reference>> observe_partition_references(
    ee_ida::s_idb_range range)
{
    const auto xrefs = [](std::uint64_t address, bool incoming, const auto& visit)
    {
        xrefblk_t ref;
        const auto ea = static_cast<ea_t>(address);
        for (bool valid = incoming ? ref.first_to(ea, XREF_FLOW) : ref.first_from(ea, XREF_FLOW);
            valid; valid = incoming ? ref.next_to() : ref.next_from())
        {
            if (!visit(ee_ida::s_metadata_xref{ref.from, ref.to, ref.iscode, ref.user, ref.type}))
            {
                return false;
            }
        }
        return true;
    };
    return ee_ida::capture_partition_references(range, xrefs);
}

bool verify_reconstructed_range(ee_ida::s_idb_range range)
{
    func_entry_info_t info;
    if (!get_func_entry_info(&info, static_cast<ea_t>(range.begin)) ||
        info.start_ea != range.begin || info.end_ea != range.end)
    {
        return false;
    }
    const auto chunks = observe_owner_chunks(range.begin, range);
    if (!chunks || chunks->size() != 1 || !chunks->front().entry ||
        chunks->front().range != range ||
        chunks->front().owners != std::vector<std::uint64_t>{range.begin})
    {
        return false;
    }
    for (auto address = range.begin; address < range.end; ++address)
    {
        const auto ea = static_cast<ea_t>(address);
        if (get_func_start(ea) != range.begin || get_fchunk_start(ea) != range.begin)
        {
            return false;
        }
    }
    return true;
}

// Returns true when a mutation was attempted, so the caller never resumes
// browsing the pre-application plan after a partial or successful change.
template<typename t_refresh>
bool offer_reconstruction(const ee_ida::s_replacement_plan& plan,
    const ee_ida::s_reconstruction_review& review,
    const ee_ida::s_reconstruction_snapshot& snapshot, t_refresh refresh)
{
    if (!review.reviewable() || !reconstruction_metadata_allowed(snapshot))
    {
        return false;
    }
    const auto unrelated_before = observe_unrelated_entries(plan.entry_chunk);
    if (!unrelated_before)
    {
        msg("EE reconstruction application refused: unrelated entry inventory unavailable.\n");
        return false;
    }
    const auto function_count = get_func_qty();
    msg("EE reconstruction preview: shorten original in place and create these exact ranges:\n");
    for (const auto& range : review.ranges)
    {
        msg("  %s [%llX, %llX)\n", range.begin == plan.owner ? "retain" : "create",
            static_cast<unsigned long long>(range.begin),
            static_cast<unsigned long long>(range.end));
    }
    if (ask_yn(ASKBTN_NO,
        "EXPERIMENTAL: reconstruct the entire reviewed owner [%llX, %llX) into %llu functions? "
        "Review every exact range in the output window. The original entry is retained, "
        "but IDA may change analysis, local metadata, or references. Use a disposable IDB backup. "
        "There is no atomic rollback; a failed operation may leave a partial partition.",
        static_cast<unsigned long long>(plan.entry_chunk.begin),
        static_cast<unsigned long long>(plan.entry_chunk.end),
        static_cast<unsigned long long>(review.ranges.size())) != ASKBTN_YES)
    {
        return false;
    }
    const auto revalidate = [&]()
    {
        if (!auto_is_ok() || !refresh())
        {
            msg("EE application revalidation: auto-analysis active or bounded plan changed.\n");
            return false;
        }
        const auto current = capture_current_snapshot(plan);
        if (!current)
        {
            msg("EE application revalidation: scoped snapshot unavailable (%d).\n",
                static_cast<int>(current.error()));
            return false;
        }
        const auto change = ee_ida::compare_snapshots(snapshot, *current);
        if (change != ee_ida::e_snapshot_change::unchanged)
        {
            msg("EE application revalidation: snapshot changed (%d).\n", static_cast<int>(change));
            return false;
        }
        const auto unrelated_now = observe_unrelated_entries(plan.entry_chunk);
        if (!unrelated_now || *unrelated_now != *unrelated_before || get_func_qty() != function_count)
        {
            msg("EE application revalidation: unrelated entry inventory changed or unavailable.\n");
            return false;
        }
        return reconstruction_metadata_allowed(*current) && auto_is_ok();
    };
    const auto shrink = [](ee_ida::s_idb_range range)
    {
        return set_func_end(static_cast<ea_t>(range.begin), static_cast<ea_t>(range.end));
    };
    const auto unoccupied = [&](ee_ida::s_idb_range range)
    {
        for (auto address = range.begin; address < range.end; ++address)
        {
            const auto ea = static_cast<ea_t>(address);
            if (get_func_start(ea) != BADADDR || get_fchunk_start(ea) != BADADDR)
            {
                msg("EE replacement range occupied at %llX.\n", static_cast<unsigned long long>(address));
                return false;
            }
        }
        for (auto address = range.begin; address < range.end; address += 4u)
        {
            const auto index = static_cast<size_t>((address - plan.entry_chunk.begin) / 4u);
            const auto now = observe_snapshot_word(address);
            if (index >= snapshot.words.size() || !now ||
                !ee_ida::preserved_word(snapshot.words[index], *now))
            {
                msg("EE replacement word changed before creation at %llX.\n",
                    static_cast<unsigned long long>(address));
                return false;
            }
            for (unsigned i = 1; i < 4u; ++i)
            {
                if (has_interior_metadata(address + i))
                {
                    msg("EE unexpected interior-byte metadata before creation at %llX.\n",
                        static_cast<unsigned long long>(address + i));
                    return false;
                }
            }
        }
        return true;
    };
    const auto create = [](ee_ida::s_idb_range range)
    {
        return add_func(static_cast<ea_t>(range.begin), static_cast<ea_t>(range.end));
    };
    const auto final_verify = [&](const auto& ranges)
    {
        const auto unrelated_after = observe_unrelated_entries(plan.entry_chunk);
        const auto references_after = observe_partition_references(plan.entry_chunk);
        if (get_func_qty() != function_count + ranges.size() - 1u ||
            !unrelated_after || *unrelated_after != *unrelated_before)
        {
            msg("EE final verification: unrelated function entry inventory differs.\n");
            return false;
        }
        if (!references_after || *references_after != snapshot.references)
        {
            msg("EE final verification: scoped cross-reference inventory differs or unavailable.\n");
            return false;
        }
        for (const auto& range : ranges)
        {
            if (!verify_reconstructed_range(range))
            {
                msg("EE final verification: ownership/boundary differs at %llX.\n",
                    static_cast<unsigned long long>(range.begin));
                return false;
            }
        }
        func_entry_info_t retained;
        if (!get_func_entry_info(&retained, static_cast<ea_t>(plan.owner), GFI_ALL) ||
            retained.start_ea != plan.owner)
        {
            msg("EE final verification: retained entry unavailable.\n");
            return false;
        }
        ee_ida::s_snapshot_entry retained_metadata{};
        retained_metadata.properties = {retained.get_flags(), retained.get_frame_id(),
            retained.get_frsize(), retained.get_frregs(), retained.get_argsize(),
            retained.get_fpd(), retained.get_color()};
        retained_metadata.name = retained.get_name();
        retained_metadata.comment = retained.get_cmt();
        retained_metadata.repeatable = retained.get_cmt_rpt();
        if (!ee_ida::preserved_entry(snapshot.entry, retained_metadata, reconstruction_analysis_flags))
        {
            msg("EE final verification: retained function metadata differs.\n");
            return false;
        }
        for (const auto& old : snapshot.words)
        {
            const auto now = observe_snapshot_word(old.ea);
            if (!now || !ee_ida::preserved_word(old, *now))
            {
                msg("EE final verification: word observation changed at %llX.\n",
                    static_cast<unsigned long long>(old.ea));
                return false;
            }
            for (unsigned i = 1; i < 4u; ++i)
            {
                if (has_interior_metadata(old.ea + i))
                {
                    msg("EE final verification: unexpected interior-byte metadata at %llX.\n",
                        static_cast<unsigned long long>(old.ea + i));
                    return false;
                }
            }
        }
        return true;
    };
    const auto result = ee_ida::apply_reviewed_partition(review, plan.entry_chunk, true,
        revalidate, shrink, unoccupied, create, verify_reconstructed_range, final_verify);
    msg("EE reconstruction: %s; mutation attempted=%d; verified ranges=%llu/%llu.\n",
        ee_ida::application_status_name(result.status),
        static_cast<int>(result.mutation_attempted),
        static_cast<unsigned long long>(result.verified_ranges),
        static_cast<unsigned long long>(review.ranges.size()));
    if (result.failed_range)
    {
        msg("  stopped at [%llX, %llX)\n",
            static_cast<unsigned long long>(result.failed_range->begin),
            static_cast<unsigned long long>(result.failed_range->end));
    }
    if (result.mutation_attempted && result.status != ee_ida::e_application_status::complete)
    {
        warning("Reconstruction stopped after a mutation attempt. The IDB may be partially changed. "
            "Inspect or restore your backup before retrying. No rollback was attempted.");
    }
    else if (result.status == ee_ida::e_application_status::complete)
    {
        msg("EE exact partition, scoped references, preserved word metadata and unrelated entry "
            "ranges verified immediately after application; subsequent IDA analysis and unrelated "
            "metadata are not qualified.\n");
        if (!auto_is_ok())
        {
            msg("EE auto-analysis is pending; re-inspect the reconstructed functions after it finishes.\n");
        }
    }
    return result.mutation_attempted;
}

std::optional<ee_ida::s_stack_word_state> observe_stack_word(std::uint64_t owner, std::uint64_t address)
{
    if (owner >= static_cast<std::uint64_t>(BADADDR) ||
        address >= static_cast<std::uint64_t>(BADADDR) - 3u)
    {
        return std::nullopt;
    }
    const auto func_ea = static_cast<ea_t>(owner);
    const auto ea = static_cast<ea_t>(address);
    const auto flags = get_flags(ea);
    insn_t instruction;
    if (!is_loaded(ea) || !is_code(flags) || get_item_head(ea) != ea ||
        get_item_size(ea) != 4 || decode_insn(&instruction, ea) != 4)
    {
        return std::nullopt;
    }
    ee_ida::s_stack_word_state state{};
    state.before = static_cast<std::int64_t>(get_func_spd(func_ea, ea));
    state.effective = static_cast<std::int64_t>(get_func_effective_spd(func_ea, ea));
    state.change = static_cast<std::int64_t>(get_func_sp_delta(func_ea, ea));
    static_assert(UA_MAXOP <= 64);
    for (int i = 0; i < UA_MAXOP; ++i)
    {
        if (is_stkvar(flags, i))
        {
            state.marked_operands |= std::uint64_t{1} << i;
        }
    }
    return state;
}

// Collect the same bounded native observations used by diagnostics. This
// function does not choose a shared primary or authorize an IDB operation.
std::optional<ee_ida::s_multichunk_observations> observe_multichunk_state(
    const ee_ida::s_replacement_plan& plan, const ee_ida::s_owner_coverage& coverage,
    const ee_ida::s_chunk_partition& partition, std::span<const std::uint8_t> bytes)
{
    if (!auto_is_ok())
    {
        return std::nullopt;
    }
    const auto database = capture_current_snapshot(plan);
    const auto frame = observe_frame_inventory(plan.owner);
    if (!database || !frame || database->input_size != bytes.size())
    {
        return std::nullopt;
    }
    // Recheck original byte mappings for all code AND data, not only the
    // candidate entry words. The caller separately verifies input identity.
    for (const auto& word : database->words)
    {
        for (unsigned i = 0; i < 4u; ++i)
        {
            if (!word.bytes[i] || !word.offsets[i] || *word.offsets[i] >= bytes.size() ||
                to_ea(*word.offsets[i]) != word.ea + i ||
                bytes[static_cast<std::size_t>(*word.offsets[i])] != *word.bytes[i])
            {
                return std::nullopt;
            }
        }
    }
    const auto inventory = observe_data_gap_inventory(coverage, bytes);
    const auto data = observe_data_gap_snapshot(inventory, bytes);
    if (!data)
    {
        return std::nullopt;
    }
    ee_ida::s_multichunk_observations result{};
    result.database = *database;
    result.frame = *frame;
    result.data = *data;
    std::size_t budget = ee_ida::max_plan_rows;
    for (const auto& candidate : plan.candidates)
    {
        auto stack = ee_ida::observe_candidate_stack(coverage, partition, plan.owner,
            candidate.entry, observe_stack_word, [] { return auto_is_ok(); },
            std::min(budget, ee_ida::max_stack_observation_words));
        if (!stack || stack->words.size() > budget)
        {
            return std::nullopt;
        }
        budget -= stack->words.size();
        result.stacks.push_back(std::move(*stack));
    }
    if (!auto_is_ok())
    {
        return std::nullopt;
    }
    return result;
}

// Keep the same operand refusal predicate before and after native operations.
bool default_operand_metadata(ea_t ea)
{
    const auto flags = get_flags(ea);
    if (is_manual_insn(ea))
    {
        return false;
    }
    for (int i = 0; i < UA_MAXOP; ++i)
    {
        if (is_defarg(flags, i) || is_forced_operand(ea, i) ||
            is_invsign(ea, flags, i) || is_bnot(ea, flags, i))
        {
            return false;
        }
    }
    return true;
}

// Deliberately narrow initial live policy. Do not copy or reinterpret
// operand representations, custom data, or manually overridden instructions.
bool multichunk_native_metadata_allowed(const ee_ida::s_multichunk_observations& state)
{
    if (!reconstruction_metadata_allowed(state.database, true))
    {
        return false;
    }
    for (const auto& word : state.database.words)
    {
        if (!default_operand_metadata(static_cast<ea_t>(word.ea)))
        {
            return false;
        }
    }
    for (const auto& item : state.data.items)
    {
        const auto ea = static_cast<ea_t>(item.range.begin);
        if (!default_operand_metadata(ea))
        {
            return false;
        }
        const auto flags = get_flags(ea);
        const auto size = item.range.end - item.range.begin;
        if (!((size == 1 && is_byte(flags)) || (size == 2 && is_word(flags)) ||
              (size == 4 && is_dword(flags)) || (size == 8 && is_qword(flags))))
        {
            return false;
        }
    }
    return auto_is_ok();
}

std::optional<ee_ida::s_observed_chunk> observe_exact_tail(ee_ida::s_idb_range range)
{
    func_tail_info_t info;
    const auto ea = static_cast<ea_t>(range.begin);
    if (!get_func_tail_info(&info, ea) || info.start_ea != range.begin ||
        info.end_ea != range.end || info.get_owner() == BADADDR || info.get_refqty() <= 0)
    {
        return std::nullopt;
    }
    const auto count = get_tail_referer_qty(ea);
    if (count != static_cast<std::size_t>(info.get_refqty()) || count > ee_ida::max_tail_referers)
    {
        return std::nullopt;
    }
    ee_ida::s_observed_chunk result{range, false, {}, static_cast<std::uint64_t>(info.get_owner())};
    for (std::size_t i = 0; i < count; ++i)
    {
        const auto parent = get_tail_referer(ea, i);
        if (parent == BADADDR)
        {
            return std::nullopt;
        }
        result.owners.push_back(parent);
    }
    std::sort(result.owners.begin(), result.owners.end());
    if (std::adjacent_find(result.owners.begin(), result.owners.end()) != result.owners.end() ||
        !std::binary_search(result.owners.begin(), result.owners.end(), *result.primary))
    {
        return std::nullopt;
    }
    return result;
}

bool verify_chunk_bytes(ee_ida::s_idb_range range, std::optional<std::uint64_t> owner,
    std::optional<std::uint64_t> chunk)
{
    for (auto address = range.begin; address < range.end; ++address)
    {
        const auto ea = static_cast<ea_t>(address);
        if (optional_ea(get_func_start(ea)) != owner || optional_ea(get_fchunk_start(ea)) != chunk)
        {
            return false;
        }
    }
    return true;
}

// Explicitly experimental; no rollback. No native mutation before the
// entire plan, primary selection and default-No confirmation are reviewed.
template<typename t_refresh>
bool offer_multichunk_reconstruction(const ee_ida::s_replacement_plan& plan,
    std::span<const std::uint8_t> bytes, t_refresh refresh)
{
    using op = ee_ida::e_multichunk_operation;
    const auto chunks = observe_owner_chunks(plan.owner, plan.entry_chunk);
    if (!chunks)
    {
        return false;
    }
    const auto coverage = ee_ida::inspect_owner_coverage(plan, *chunks);
    const auto partition = ee_ida::partition_walk_chunks(plan);
    if (!coverage || !partition)
    {
        return false;
    }
    const auto structural = ee_ida::build_multichunk_proposal(plan, *coverage);
    if (!structural || (structural->tails.empty() && structural->uncovered.empty()) ||
        structural->entries.size() + structural->tails.size() + structural->uncovered.size() > 128)
    {
        return false;
    }
    const auto before = observe_multichunk_state(plan, *coverage, *partition, bytes);
    if (!before)
    {
        return false;
    }
    const auto unrelated = observe_unrelated_entries(plan.entry_chunk);
    const auto original_count = get_func_qty();
    if (!unrelated)
    {
        return false;
    }
    const auto after = observe_multichunk_state(plan, *coverage, *partition, bytes);
    if (!after)
    {
        return false;
    }
    const auto is_call = [](unsigned type) { return type == fl_CF || type == fl_CN; };
    const auto identity = [&](const auto& state)
    {
        return ee_ida::verify_identity(bytes, state.database.input_size, state.database.digest) ==
            ee_ida::e_identity::match;
    };
    const bool metadata_allowed = multichunk_native_metadata_allowed(*after);
    const auto first_review = ee_ida::review_multichunk_application(plan, *coverage,
        *before, *after, identity(*after), metadata_allowed, {}, is_call);
    if (!first_review && first_review.error() != ee_ida::e_multichunk_gate::primary)
    {
        msg("EE multi-chunk application refused: %s.\n", ee_ida::multichunk_gate_name(first_review.error()));
        return false;
    }
    if (ask_yn(ASKBTN_NO, "Review an EXPERIMENTAL multi-chunk reconstruction proposal? "
        "No changes will be made until a separate final confirmation.") != ASKBTN_YES)
    {
        return false;
    }
    std::map<std::uint64_t, std::uint64_t> primaries;
    for (const auto& tail : structural->tails)
    {
        if (tail.primary)
        {
            continue;
        }
        msg("EE shared tail [%llX, %llX): choose explicit primary %llX or %llX.\n",
            static_cast<unsigned long long>(tail.range.begin), static_cast<unsigned long long>(tail.range.end),
            static_cast<unsigned long long>(tail.parents[0]), static_cast<unsigned long long>(tail.parents[1]));
        ea_t selected = BADADDR;
        if (!ask_addr(&selected, "Shared-tail primary: enter one of the exact parent addresses in the output") ||
            !std::binary_search(tail.parents.begin(), tail.parents.end(), static_cast<std::uint64_t>(selected)))
        {
            return false;
        }
        primaries.emplace(tail.range.begin, selected);
    }
    const auto reviewed = ee_ida::review_multichunk_application(plan, *coverage,
        *before, *after, identity(*after), metadata_allowed, primaries, is_call);
    if (!reviewed)
    {
        msg("EE multi-chunk application refused: %s.\n", ee_ida::multichunk_gate_name(reviewed.error()));
        return false;
    }
    msg("EE exact multi-chunk application proposal (all ranges):\n");
    for (const auto& entry : reviewed->entries)
    {
        msg("  %s [%llX, %llX)\n", entry == reviewed->retained ? "retain" : "create",
            static_cast<unsigned long long>(entry.begin), static_cast<unsigned long long>(entry.end));
    }
    for (const auto& tail : reviewed->tails)
    {
        msg("  tail [%llX, %llX) primary=%llX\n",
            static_cast<unsigned long long>(tail.range.begin), static_cast<unsigned long long>(tail.range.end),
            static_cast<unsigned long long>(*tail.primary));
        for (const auto parent : tail.parents)
        {
            msg("    parent %llX\n", static_cast<unsigned long long>(parent));
        }
    }
    for (const auto& gap : reviewed->uncovered)
    {
        msg("  preserve data without function ownership [%llX, %llX)\n",
            static_cast<unsigned long long>(gap.begin), static_cast<unsigned long long>(gap.end));
    }
    if (ask_yn(ASKBTN_NO, "EXPERIMENTAL: apply all exact ranges and tail parents in the output? "
        "Use a disposable IDB backup. Failure can leave partial changes; no atomic rollback. "
        "Immediate verification is not qualification after auto-analysis or reopening.") != ASKBTN_YES)
    {
        return false;
    }
    const auto revalidate = [&]()
    {
        if (!auto_is_ok() || !refresh() || get_func_qty() != original_count ||
            observe_unrelated_entries(plan.entry_chunk) != unrelated)
        {
            return false;
        }
        const auto current = observe_multichunk_state(plan, *coverage, *partition, bytes);
        if (!current)
        {
            return false;
        }
        const auto again = ee_ida::review_multichunk_application(plan, *coverage, *after, *current,
            identity(*current), multichunk_native_metadata_allowed(*current), primaries, is_call);
        return again && *again == *reviewed;
    };
    std::map<std::uint64_t, ee_ida::s_observed_chunk> attached;
    const auto preserved_code = [&](ee_ida::s_idb_range range)
    {
        for (auto address = range.begin; address < range.end; address += 4u)
        {
            const auto index = static_cast<std::size_t>((address - plan.owner) / 4u);
            const auto now = observe_snapshot_word(address);
            if (index >= after->database.words.size() || !now ||
                !ee_ida::preserved_word(after->database.words[index], *now) ||
                !default_operand_metadata(static_cast<ea_t>(address)))
            {
                return false;
            }
            for (unsigned i = 1; i < 4u; ++i)
            {
                if (has_interior_metadata(address + i))
                {
                    return false;
                }
            }
        }
        return true;
    };
    const auto ready = [&](const ee_ida::s_multichunk_step& step)
    {
        if (!preserved_code(step.range))
        {
            return false;
        }
        if (step.operation == op::shrink)
        {
            return verify_reconstructed_range(reviewed->original);
        }
        if (step.operation == op::create)
        {
            return verify_chunk_bytes(step.range, {}, {});
        }
        const auto found = attached.find(step.range.begin);
        if (found == attached.end())
        {
            return verify_chunk_bytes(step.range, {}, {});
        }
        return observe_exact_tail(step.range) == found->second &&
            !std::binary_search(found->second.owners.begin(), found->second.owners.end(), step.parent);
    };
    const auto apply = [](const ee_ida::s_multichunk_step& step)
    {
        switch (step.operation)
        {
        case op::shrink:
            return set_func_end(static_cast<ea_t>(step.range.begin), static_cast<ea_t>(step.range.end));
        case op::create:
            return add_func(static_cast<ea_t>(step.range.begin), static_cast<ea_t>(step.range.end));
        case op::attach:
            return append_func_tail_ea(static_cast<ea_t>(step.parent),
                static_cast<ea_t>(step.range.begin), static_cast<ea_t>(step.range.end));
        }
        return false;
    };
    const auto verify = [&](const ee_ida::s_multichunk_step& step)
    {
        if (step.operation != op::attach)
        {
            return verify_reconstructed_range(step.range) && preserved_code(step.range);
        }
        auto [found, inserted] = attached.try_emplace(step.range.begin,
            ee_ida::s_observed_chunk{step.range, false, {}, step.parent});
        (void)inserted;
        found->second.owners.push_back(step.parent);
        std::sort(found->second.owners.begin(), found->second.owners.end());
        return observe_exact_tail(step.range) == found->second &&
            verify_chunk_bytes(step.range, found->second.primary, step.range.begin) &&
            preserved_code(step.range);
    };
    const auto final = [&](const ee_ida::s_multichunk_proposal& proposal)
    {
        using final_status = ee_ida::e_multichunk_final;
        if (!auto_is_ok())
        {
            return final_status::analysis_pending;
        }
        if (get_func_qty() != original_count + proposal.entries.size() - 1u ||
            observe_unrelated_entries(plan.entry_chunk) != unrelated ||
            observe_partition_references(plan.entry_chunk) != after->database.references)
        {
            return final_status::failed;
        }
        for (const auto& entry : proposal.entries)
        {
            func_entry_info_t info;
            if (!get_func_entry_info(&info, static_cast<ea_t>(entry.begin), GFI_ALL) ||
                info.start_ea != entry.begin || info.end_ea != entry.end ||
                !verify_chunk_bytes(entry, entry.begin, entry.begin) || !preserved_code(entry))
            {
                return final_status::failed;
            }
            auto current = observe_owner_chunks(entry.begin, entry);
            const auto expected = ee_ida::expected_multichunk_inventory(proposal, entry.begin);
            if (!current || !expected)
            {
                return final_status::failed;
            }
            for (auto& chunk : *current)
            {
                std::sort(chunk.owners.begin(), chunk.owners.end());
            }
            std::sort(current->begin(), current->end(), [](const auto& a, const auto& b)
                { return a.range.begin < b.range.begin; });
            if (*current != *expected)
            {
                return final_status::failed;
            }
            if (entry == proposal.retained)
            {
                ee_ida::s_snapshot_entry metadata{};
                metadata.properties = {info.get_flags(), info.get_frame_id(), info.get_frsize(),
                    info.get_frregs(), info.get_argsize(), info.get_fpd(), info.get_color()};
                metadata.name = info.get_name();
                metadata.comment = info.get_cmt();
                metadata.repeatable = info.get_cmt_rpt();
                if (!ee_ida::preserved_entry(after->database.entry, metadata, reconstruction_analysis_flags))
                {
                    return final_status::failed;
                }
            }
        }
        for (const auto& tail : proposal.tails)
        {
            if (!verify_chunk_bytes(tail.range, tail.primary, tail.range.begin) || !preserved_code(tail.range))
            {
                return final_status::failed;
            }
        }
        for (const auto& gap : proposal.uncovered)
        {
            if (!verify_chunk_bytes(gap, {}, {}))
            {
                return final_status::failed;
            }
        }
        // Recapture the original data coordinates, not new function gaps.
        ee_ida::s_data_gap_report fixed{};
        for (const auto& item : after->data.items)
        {
            fixed.items.push_back({item.range, ee_ida::e_data_gap_status::observed_data,
                item.bytes.front().offset});
        }
        for (const auto& item : after->data.items)
        {
            if (!default_operand_metadata(static_cast<ea_t>(item.range.begin)))
            {
                return final_status::failed;
            }
        }
        const auto data_now = observe_data_gap_snapshot(fixed, bytes);
        if (!data_now || ee_ida::compare_data_preservation(after->data, *data_now) !=
            ee_ida::e_data_preservation_change::unchanged)
        {
            return final_status::failed;
        }
        const auto retained_frame = observe_frame_inventory(plan.owner);
        if (!retained_frame || *retained_frame != after->frame)
        {
            return final_status::failed;
        }
        // Newly created functions are not allowed to silently acquire
        // frame metadata during the immediate verified scope.
        for (const auto& entry : proposal.entries)
        {
            const auto state = observe_frame_inventory(entry.begin);
            if (!state || state->frame_id || state->locals || state->saved || state->purged_args ||
                state->frame_pointer_delta || !state->points.empty() || !state->regvars.empty() ||
                !state->labels.empty())
            {
                return final_status::failed;
            }
        }
        for (const auto& stack : after->stacks)
        {
            const auto candidate = std::find_if(plan.candidates.begin(), plan.candidates.end(),
                [&](const auto& row) { return row.entry == stack.entry; });
            if (candidate == plan.candidates.end() || !candidate->idb_entry)
            {
                return final_status::failed;
            }
            for (const auto& word : stack.words)
            {
                if (observe_stack_word(*candidate->idb_entry, word.ea) != word.state)
                {
                    return final_status::failed;
                }
            }
        }
        return auto_is_ok() ? final_status::verified : final_status::analysis_pending;
    };
    const auto result = ee_ida::apply_multichunk_proposal(*reviewed, true, revalidate,
        ready, apply, verify, final);
    msg("EE multi-chunk application: %s; mutation attempted=%d verified steps=%llu.\n",
        ee_ida::multichunk_result_name(result.status), static_cast<int>(result.mutation_attempted),
        static_cast<unsigned long long>(result.verified_steps));
    if (result.failed_step)
    {
        msg("  stopped at operation=%d [%llX, %llX) parent=%llX\n",
            static_cast<int>(result.failed_step->operation),
            static_cast<unsigned long long>(result.failed_step->range.begin),
            static_cast<unsigned long long>(result.failed_step->range.end),
            static_cast<unsigned long long>(result.failed_step->parent));
    }
    if (result.status == ee_ida::e_multichunk_result::analysis_pending)
    {
        warning("All requested operations were individually verified, but auto-analysis is pending. "
            "Final preservation remains unverified. Inspect the exact proposal after analysis settles; "
            "do not repeat application against the old plan. No rollback was attempted.");
    }
    else if (result.mutation_attempted && result.status != ee_ida::e_multichunk_result::complete)
    {
        warning("Multi-chunk application stopped after a mutation attempt or verification unavailable. "
            "The IDB may be partially changed. Inspect or restore the backup; no rollback was attempted.");
    }
    else if (result.status == ee_ida::e_multichunk_result::complete)
    {
        msg("EE immediate scoped partition, data, references, frame/stack observations and unrelated "
            "entry ranges verified. Subsequent analysis, reopened IDB and unrelated metadata unqualified.\n");
    }
    return result.mutation_attempted;
}

void report_multichunk_gate(const ee_ida::s_replacement_plan& plan,
    const ee_ida::s_owner_coverage& coverage, const ee_ida::s_chunk_partition& partition,
    std::span<const std::uint8_t> bytes, bool identity_matches)
{
    const auto before = observe_multichunk_state(plan, coverage, partition, bytes);
    const auto after = observe_multichunk_state(plan, coverage, partition, bytes);
    if (!before || !after)
    {
        msg("EE multi-chunk native evidence unavailable; inspection only.\n");
        return;
    }
    const bool supported_metadata = multichunk_native_metadata_allowed(*after);
    const auto review = ee_ida::review_multichunk_application(plan, coverage, *before, *after,
        identity_matches, supported_metadata, {},
        [](unsigned type) { return type == fl_CF || type == fl_CN; });
    if (!review)
    {
        msg("EE multi-chunk native gate: %s; no application.\n",
            ee_ida::multichunk_gate_name(review.error()));
    }
    else
    {
        msg("EE multi-chunk scoped native evidence matched; operand and unrelated-state "
            "qualification and confirmation still required. No application.\n");
    }
}

void report_candidate_chunks(const ee_ida::s_replacement_plan& plan, std::uint32_t selected,
    std::span<const std::uint8_t> bytes, bool identity_matches)
{
    auto partition = ee_ida::partition_walk_chunks(plan);
    if (!partition && partition.error() == ee_ida::e_chunk_partition_error::incomplete_walk)
    {
        partition = ee_ida::partition_walk_chunks(plan, ee_ida::max_plan_rows, true);
    }
    if (!partition)
    {
        msg("EE candidate chunk partition refused: %s; incomplete peers remain unresolved.\n",
            ee_ida::chunk_partition_error_name(partition.error()));
        return;
    }
    const auto observed = observe_owner_chunks(plan.owner, plan.entry_chunk);
    if (!observed)
    {
        msg("EE candidate chunk review unavailable: existing owner inventory refused.\n");
        return;
    }
    const auto coverage = ee_ida::inspect_owner_coverage(plan, *observed);
    if (!coverage)
    {
        msg("EE candidate chunk review unavailable: invalid observed owner coverage.\n");
        return;
    }
    const auto multi = ee_ida::build_multichunk_proposal(plan, *coverage);
    if (!multi)
    {
        msg("EE multi-chunk structural preview refused: %s.\n",
            ee_ida::multichunk_plan_error_name(multi.error()));
    }
    else
    {
        msg("EE multi-chunk structural preview: entries=%llu tails=%llu uncovered ranges=%llu. "
            "Data/frame/xref review and explicit confirmation still required; no application.\n",
            static_cast<unsigned long long>(multi->entries.size()),
            static_cast<unsigned long long>(multi->tails.size()),
            static_cast<unsigned long long>(multi->uncovered.size()));
        std::size_t remaining = 128;
        for (const auto& range : multi->entries)
        {
            if (remaining == 0)
            {
                break;
            }
            --remaining;
            msg("  %s entry [%llX, %llX)\n", range == multi->retained ? "retain" : "new",
                static_cast<unsigned long long>(range.begin), static_cast<unsigned long long>(range.end));
        }
        for (const auto& tail : multi->tails)
        {
            if (remaining == 0)
            {
                break;
            }
            --remaining;
            msg("  %s tail [%llX, %llX) parents=%llu%s\n",
                tail.primary ? "private" : "shared hypothesis",
                static_cast<unsigned long long>(tail.range.begin),
                static_cast<unsigned long long>(tail.range.end),
                static_cast<unsigned long long>(tail.parents.size()),
                tail.primary ? "" : "; primary undecided");
            for (const auto parent : tail.parents)
            {
                msg("    candidate IDB parent %llX\n", static_cast<unsigned long long>(parent));
            }
        }
        for (const auto& gap : multi->uncovered)
        {
            if (remaining == 0)
            {
                break;
            }
            --remaining;
            msg("  uncovered [%llX, %llX); preservation review required\n",
                static_cast<unsigned long long>(gap.begin), static_cast<unsigned long long>(gap.end));
        }
        const auto total = multi->entries.size() + multi->tails.size() + multi->uncovered.size();
        if (total > 128)
        {
            msg("  %llu structural preview rows omitted.\n",
                static_cast<unsigned long long>(total - 128));
        }
    }
    if (multi)
    {
        report_multichunk_gate(plan, *coverage, *partition, bytes, identity_matches);
    }
    const auto frame_state = observe_frame_inventory(plan.owner);
    if (frame_state)
    {
        const auto frame_scope = ee_ida::inspect_candidate_frame_scope(*frame_state, *coverage,
            *partition, selected);
        if (frame_scope)
        {
            msg("EE candidate frame scope: ELF %08X; SP points exclusive=%llu shared=%llu boundary=%llu; "
                "local labels exclusive=%llu shared=%llu; register variables intersecting=%llu "
                "crossing=%llu shared=%llu. %s. Existing owner only.\n",
                static_cast<unsigned>(selected),
                static_cast<unsigned long long>(frame_scope->exclusive_points),
                static_cast<unsigned long long>(frame_scope->shared_points),
                static_cast<unsigned long long>(frame_scope->boundary_points),
                static_cast<unsigned long long>(frame_scope->exclusive_labels),
                static_cast<unsigned long long>(frame_scope->shared_labels),
                static_cast<unsigned long long>(frame_scope->intersecting_regvars),
                static_cast<unsigned long long>(frame_scope->crossing_regvars),
                static_cast<unsigned long long>(frame_scope->shared_regvars),
                ee_ida::frame_scope_review_name(frame_scope->review));
        }
        else
        {
            msg("EE candidate frame scope refused: %s.\n",
                ee_ida::chunk_partition_error_name(frame_scope.error()));
        }
    }
    else
    {
        msg("EE candidate frame scope unavailable.\n");
    }
    const auto stack_state = ee_ida::observe_candidate_stack(*coverage, *partition, plan.owner,
        selected, observe_stack_word, [] { return auto_is_ok(); });
    if (!stack_state)
    {
        msg("EE candidate stack observations refused (%d).\n", static_cast<int>(stack_state.error()));
    }
    else
    {
        msg("EE candidate stack observations: words=%llu missing=%llu nonzero SP=%llu "
            "stack-variable marks=%llu shared marked words=%llu complete partition=%d. "
            "Old-owner IDA observations only; zero is not guest stack proof.\n",
            static_cast<unsigned long long>(stack_state->words.size()),
            static_cast<unsigned long long>(stack_state->missing),
            static_cast<unsigned long long>(stack_state->nonzero),
            static_cast<unsigned long long>(stack_state->marked),
            static_cast<unsigned long long>(stack_state->shared_marked),
            static_cast<int>(stack_state->complete_partition));
        std::size_t detail = 0, omitted = 0;
        for (const auto& word : stack_state->words)
        {
            if (word.state && word.state->before == 0 && word.state->effective == 0 &&
                word.state->change == 0 && word.state->marked_operands == 0)
            {
                continue;
            }
            if (detail == 128)
            {
                ++omitted;
                continue;
            }
            ++detail;
            if (!word.state)
            {
                msg("  stack observation unavailable at IDB %llX\n",
                    static_cast<unsigned long long>(word.ea));
                continue;
            }
            msg("  stack IDB %llX before=%lld effective=%lld change=%lld operand mask=%llX shared=%d\n",
                static_cast<unsigned long long>(word.ea),
                static_cast<long long>(word.state->before),
                static_cast<long long>(word.state->effective),
                static_cast<long long>(word.state->change),
                static_cast<unsigned long long>(word.state->marked_operands), static_cast<int>(word.shared));
        }
        if (omitted != 0)
        {
            msg("  %llu stack observation rows omitted.\n", static_cast<unsigned long long>(omitted));
        }
    }
    const auto review = ee_ida::review_selected_chunks(plan, *partition, *coverage, selected);
    if (!review)
    {
        msg("EE candidate chunk review refused: %s.\n",
            ee_ida::chunk_partition_error_name(review.error()));
        return;
    }
    msg("EE candidate chunks: ELF %08X, %llu selected runs of %llu group runs, %llu omitted. "
        "Structural hypotheses only; no proposed primary owner or application authorization.\n",
        static_cast<unsigned>(selected),
        static_cast<unsigned long long>(review->total_rows),
        static_cast<unsigned long long>(partition->chunks.size()),
        static_cast<unsigned long long>(review->omitted_rows));
    if (!partition->incomplete_entries.empty())
    {
        msg("EE partial membership: %llu incomplete candidate walks; all run parent sets "
            "are observations only, not complete proposals.\n",
            static_cast<unsigned long long>(partition->incomplete_entries.size()));
        const auto count = std::min(partition->incomplete_entries.size(), std::size_t{128});
        for (std::size_t i = 0; i < count; ++i)
        {
            msg("  incomplete ELF entry %08X\n",
                static_cast<unsigned>(partition->incomplete_entries[i]));
        }
        if (count < partition->incomplete_entries.size())
        {
            msg("  %llu incomplete entries omitted from output.\n",
                static_cast<unsigned long long>(partition->incomplete_entries.size() - count));
        }
    }
    std::size_t parent_budget = 512, piece_budget = 512, evidence_budget = 512;
    std::size_t evidence_runs = 0;
    for (const auto& item : review->rows)
    {
        const auto& chunk = partition->chunks.at(item.chunk_index);
        msg("  ELF [%llX, %llX) IDB [%llX, %llX): %s; candidate parents=%llu, "
            "shared-exit pairs=%llu/%llu alternate pairs=%llu.\n",
            static_cast<unsigned long long>(chunk.linked.begin),
            static_cast<unsigned long long>(chunk.linked.end),
            static_cast<unsigned long long>(chunk.mapped.begin),
            static_cast<unsigned long long>(chunk.mapped.end),
            ee_ida::candidate_chunk_shape_name(item.shape),
            static_cast<unsigned long long>(chunk.parents.size()),
            static_cast<unsigned long long>(item.shared_exit_pairs),
            static_cast<unsigned long long>(item.pair_checks),
            static_cast<unsigned long long>(item.alternate_pairs));
        if (evidence_runs < 8u)
        {
            ++evidence_runs;
            const auto evidence = ee_ida::inspect_chunk_evidence(plan, chunk);
            if (!evidence)
            {
                msg("    exact word evidence refused: %s.\n",
                    ee_ida::chunk_partition_error_name(evidence.error()));
            }
            else
            {
                std::size_t missing = 0, disagreements = 0;
                for (const auto& word : evidence->words)
                {
                    missing += word.missing != 0 ? 1u : 0u;
                    disagreements += word.disagreement ? 1u : 0u;
                }
                msg("    word evidence: missing ownership observations=%llu conflicting=%llu "
                    "missing delay associations=%llu.\n",
                    static_cast<unsigned long long>(missing),
                    static_cast<unsigned long long>(disagreements),
                    static_cast<unsigned long long>(evidence->missing_delay_parents));
                const auto delay_count = std::min(evidence_budget, evidence->delays.size());
                for (std::size_t k = 0; k < delay_count; ++k)
                {
                    const auto& delay = evidence->delays[k];
                    msg("      ELF entry %08X: instruction %08X delay %08X%s\n",
                        static_cast<unsigned>(delay.entry), static_cast<unsigned>(delay.instruction),
                        static_cast<unsigned>(delay.slot), delay.same_run ? "" : " (cross-run)");
                }
                evidence_budget -= delay_count;
                if (delay_count < evidence->delays.size())
                {
                    msg("      %llu delay associations omitted.\n",
                        static_cast<unsigned long long>(evidence->delays.size() - delay_count));
                }
            }
        }
        const auto parent_count = std::min(parent_budget, chunk.parents.size());
        for (std::size_t i = 0; i < parent_count; ++i)
        {
            msg("    candidate parent ELF %08X%s\n", static_cast<unsigned>(chunk.parents[i]),
                std::binary_search(chunk.entries.begin(), chunk.entries.end(), chunk.parents[i]) ?
                    " (entry in run)" : "");
        }
        parent_budget -= parent_count;
        if (parent_count < chunk.parents.size())
        {
            msg("    %llu candidate parents omitted from output.\n",
                static_cast<unsigned long long>(chunk.parents.size() - parent_count));
        }
        const auto piece_count = std::min(piece_budget, item.pieces.size());
        for (std::size_t i = 0; i < piece_count; ++i)
        {
            const auto& piece = item.pieces[i];
            msg("    IDB [%llX, %llX): ",
                static_cast<unsigned long long>(piece.range.begin),
                static_cast<unsigned long long>(piece.range.end));
            if (!piece.observed)
            {
                msg("outside selected-owner inventory; ownership unknown here.\n");
                continue;
            }
            const auto& existing = coverage->chunks.at(*piece.observed).chunk;
            msg("existing %s at %llX; observed primary=%llX parents=%llu\n",
                existing.entry ? "entry" : "tail",
                static_cast<unsigned long long>(existing.range.begin),
                static_cast<unsigned long long>(*existing.primary),
                static_cast<unsigned long long>(existing.owners.size()));
            const auto existing_count = std::min(parent_budget, existing.owners.size());
            for (std::size_t j = 0; j < existing_count; ++j)
            {
                msg("      observed IDB parent %llX\n",
                    static_cast<unsigned long long>(existing.owners[j]));
            }
            parent_budget -= existing_count;
            if (existing_count < existing.owners.size())
            {
                msg("      %llu observed parents omitted from output.\n",
                    static_cast<unsigned long long>(existing.owners.size() - existing_count));
            }
        }
        piece_budget -= piece_count;
        if (piece_count < item.pieces.size())
        {
            msg("    %llu existing-inventory pieces omitted from output.\n",
                static_cast<unsigned long long>(item.pieces.size() - piece_count));
        }
    }
    if (evidence_runs < review->rows.size())
    {
        msg("  Exact word evidence omitted for %llu displayed runs (work bound).\n",
            static_cast<unsigned long long>(review->rows.size() - evidence_runs));
    }
}

void show_boundaries(std::span<const std::uint8_t> bytes, const ee_ida::s_scan& scan)
{
    c_boundary_observer inventory_observer;
    const auto inventory = ee_ida::inspect_boundaries(scan, std::ref(inventory_observer));
    if (!inventory)
    {
        warning("Boundary inventory budget exceeded; no partial report.");
        return;
    }
    msg("EE boundary inventory: retained=%llu, owned=%llu, interior=%llu, "
        "unowned=%llu, chunk-only=%llu, unverified=%llu, excluded=%llu, observed owners=%llu. "
        "These are provisional observations, not distinct functions.\n",
        static_cast<unsigned long long>(inventory->retained),
        static_cast<unsigned long long>(inventory->owned),
        static_cast<unsigned long long>(inventory->interior),
        static_cast<unsigned long long>(inventory->unowned),
        static_cast<unsigned long long>(inventory->chunk_only),
        static_cast<unsigned long long>(inventory->unverified),
        static_cast<unsigned long long>(inventory->excluded),
        static_cast<unsigned long long>(inventory->groups.size()));
    msg("EE owner memberships=%llu, shared candidate entries=%llu, unknown owner sets=%llu. "
        "Interior count is per owner membership.\n",
        static_cast<unsigned long long>(inventory->memberships),
        static_cast<unsigned long long>(inventory->shared_entries),
        static_cast<unsigned long long>(inventory->unknown_owners));
    if (inventory->groups.empty())
    {
        info("No verified retained interior entries observed in existing IDA functions.");
        return;
    }
    c_boundary_chooser owners(*inventory);
    const auto chosen = owners.choose();
    if (chosen < 0 || static_cast<size_t>(chosen) >= owners.get_count())
    {
        return;
    }
    const auto& group = inventory->groups.at(static_cast<size_t>(chosen));
    c_boundary_observer planner_observer;
    ee_ida::s_scan subset{};
    for (const auto index : group.members)
    {
        const auto& candidate = scan.rows.at(index);
        const auto current = planner_observer(candidate);
        if (ee_ida::belongs_to(current, group.owner))
        {
            subset.rows.push_back(candidate);
        }
    }
    if (subset.rows.empty())
    {
        warning("Observed ownership changed; repeat the inventory.");
        return;
    }
    std::optional<ee_ida::s_candidate> chosen_candidate;
    const auto planner_file = ee_ida::ee::elf::c_file::open(bytes);
    func_entry_info_t chunk_info;
    if (planner_file && get_func_entry_info(&chunk_info, static_cast<ea_t>(group.owner)) &&
        chunk_info.start_ea == group.owner && !group.members.empty())
    {
        const auto budget = ee_ida::max_plan_mapping_work / group.members.size();
        const auto walk = [&](std::uint32_t pc)
        {
            return ee_ida::inspect_candidate(*planner_file, pc, scan, false,
                ee_ida::max_flow_nodes, budget);
        };
        const auto plan = ee_ida::plan_replacements(scan, group,
            {chunk_info.start_ea, chunk_info.end_ea}, walk, std::ref(planner_observer));
        if (plan)
        {
            msg("EE replacement inventory: owner=%llX, entry chunk coverage=%llu, "
                "same-owner code=%llu, uncovered=%llu bytes, overlapping linked words=%llu. "
                "Entry-chunk view; no changes.\n",
                static_cast<unsigned long long>(plan->owner),
                static_cast<unsigned long long>(plan->covered_bytes),
                static_cast<unsigned long long>(plan->code_bytes),
                static_cast<unsigned long long>(plan->uncovered_bytes),
                static_cast<unsigned long long>(plan->overlapping_words));
            report_owner_chunks(*plan, bytes);
            const auto gaps = ee_ida::classify_gaps(*plan, classify_gap_word);
            msg("EE uncovered IDB word starts: code=%llu data=%llu tail=%llu unknown=%llu "
                "unloaded=%llu unexamined=%llu; %llu uncovered intervals. Not ELF verification.\n",
                static_cast<unsigned long long>(gaps.code),
                static_cast<unsigned long long>(gaps.data),
                static_cast<unsigned long long>(gaps.tail),
                static_cast<unsigned long long>(gaps.unknown),
                static_cast<unsigned long long>(gaps.unloaded),
                static_cast<unsigned long long>(gaps.unexamined),
                static_cast<unsigned long long>(plan->uncovered_ranges.size()));
            const auto before = capture_current_snapshot(*plan);
            if (!before)
            {
                msg("EE scoped snapshot unavailable (%d); read-only inspection only.\n",
                    static_cast<int>(before.error()));
            }
            c_replacement_chooser proposals(*plan, scan, group);
            const auto proposal = proposals.choose();
            if (proposal < 0 || static_cast<size_t>(proposal) >= proposals.get_count())
            {
                return;
            }
            const auto after = capture_current_snapshot(*plan);
            if (before)
            {
                if (!after)
                {
                    warning("Reconstruction observation unavailable after review; repeat the inventory.");
                    return;
                }
                const auto change = ee_ida::compare_snapshots(*before, *after);
                if (change != ee_ida::e_snapshot_change::unchanged)
                {
                    warning("Reconstruction observations changed (%d); repeat the inventory.",
                        static_cast<int>(change));
                    return;
                }
                msg("EE scoped owner snapshot unchanged across chooser review; not mutation authorization.\n");
            }
            const auto review = ee_ida::review_reconstruction(*plan,
                before ? &*before : nullptr, after ? &*after : nullptr,
                after && ee_ida::verify_identity(bytes, after->input_size, after->digest) ==
                    ee_ida::e_identity::match,
                [](unsigned type) { return type == fl_CF || type == fl_CN; });
            if (review.reviewable())
            {
                // Re-run bounded walks using fresh ownership and byte mappings.
                c_boundary_observer recheck_observer;
                const auto refreshed = ee_ida::plan_replacements(scan, group,
                    plan->entry_chunk, walk, std::ref(recheck_observer));
                if (refreshed && *refreshed == *plan && auto_is_ok())
                {
                    msg("EE conservative reconstruction proposal: %llu disjoint ranges; "
                        "named=%llu typed=%llu commented=%llu user-xref visits=%llu. "
                        "Initial experimental application requires further metadata checks and confirmation.\n",
                        static_cast<unsigned long long>(review.ranges.size()),
                        static_cast<unsigned long long>(review.named),
                        static_cast<unsigned long long>(review.typed),
                        static_cast<unsigned long long>(review.commented),
                        static_cast<unsigned long long>(review.user_xrefs));
                    const auto refresh = [&]()
                    {
                        c_boundary_observer fresh_observer;
                        const auto fresh = ee_ida::plan_replacements(scan, group,
                            plan->entry_chunk, walk, std::ref(fresh_observer));
                        return fresh && *fresh == *plan;
                    };
                    if (offer_reconstruction(*plan, review, *after, refresh))
                    {
                        return;
                    }
                }
                else
                {
                    msg("EE reconstruction refused: bounded plan changed or auto-analysis active.\n");
                }
            }
            else
            {
                for (const auto reason : review.refusals)
                {
                    msg("EE reconstruction refused: %s.\n",
                        ee_ida::reconstruction_refusal_name(reason));
                }
            }
            const auto refresh_multi = [&]()
            {
                c_boundary_observer fresh_observer;
                const auto fresh = ee_ida::plan_replacements(scan, group,
                    plan->entry_chunk, walk, std::ref(fresh_observer));
                return fresh && *fresh == *plan;
            };
            if (offer_multichunk_reconstruction(*plan, bytes, refresh_multi))
            {
                return;
            }
            const auto index = static_cast<size_t>(proposal);
            chosen_candidate = scan.rows.at(group.members.at(index));
            const auto& row = plan->candidates.at(index);
            report_candidate_chunks(*plan, row.entry, bytes,
                after && ee_ida::verify_identity(bytes, after->input_size, after->digest) ==
                    ee_ida::e_identity::match);
            const auto overlap_report = ee_ida::inspect_walk_overlaps(*plan, index);
            if (!overlap_report)
            {
                msg("EE exact overlap report unavailable: invalid or incomplete membership inventory.\n");
            }
            else
            {
                msg("EE exact overlap: selected ELF %08X, unique shared PCs=%llu, peers=%llu, "
                    "incomplete or empty peer walks=%llu. Candidate membership, not ownership.\n",
                    static_cast<unsigned>(row.entry),
                    static_cast<unsigned long long>(overlap_report->unique_common_words),
                    static_cast<unsigned long long>(overlap_report->peers.size()),
                    static_cast<unsigned long long>(overlap_report->unobserved_peers));
                for (const auto& peer : overlap_report->peers)
                {
                    msg("  peer ELF %08X: common=%llu selected-only=%llu peer-only=%llu "
                        "ordinary/ordinary=%llu delay/delay=%llu differing roles=%llu "
                        "mapping missing/different=%llu selected reaches peer entry=%d "
                        "peer reaches selected entry=%d incomplete=%d omitted runs=%llu\n",
                        static_cast<unsigned>(peer.entry),
                        static_cast<unsigned long long>(peer.common_words),
                        static_cast<unsigned long long>(peer.selected_words - peer.common_words),
                        static_cast<unsigned long long>(peer.peer_words - peer.common_words),
                        static_cast<unsigned long long>(peer.ordinary_both),
                        static_cast<unsigned long long>(peer.delay_both),
                        static_cast<unsigned long long>(peer.mixed_roles),
                        static_cast<unsigned long long>(peer.mapping_disagreement),
                        static_cast<int>(peer.selected_contains_peer_entry),
                        static_cast<int>(peer.peer_contains_selected_entry),
                        static_cast<int>(peer.peer_incomplete),
                        static_cast<unsigned long long>(peer.omitted_runs));
                    const auto peer_candidate = std::find_if(plan->candidates.begin(),
                        plan->candidates.end(), [&](const auto& candidate)
                        {
                            return candidate.entry == peer.entry;
                        });
                    if (peer_candidate != plan->candidates.end())
                    {
                        const auto shape = ee_ida::classify_overlap_shape(row, *peer_candidate);
                        msg("    shape: %s; common ordinary=%llu common returns=%llu "
                            "ingress selected/peer=%llu/%llu containment selected/peer=%d/%d. "
                            "Structural evidence only.\n",
                            ee_ida::overlap_shape_name(shape.kind),
                            static_cast<unsigned long long>(shape.common_ordinary),
                            static_cast<unsigned long long>(shape.common_returns),
                            static_cast<unsigned long long>(shape.selected_ingress),
                            static_cast<unsigned long long>(shape.peer_ingress),
                            static_cast<int>(shape.selected_contains_peer_walk),
                            static_cast<int>(shape.peer_contains_selected_walk));
                    }
                    for (const auto& run : peer.runs)
                    {
                        msg("    common ELF [%llX, %llX) %s / %s",
                            static_cast<unsigned long long>(run.linked.begin),
                            static_cast<unsigned long long>(run.linked.end),
                            ee_ida::walk_role_name(run.selected_role),
                            ee_ida::walk_role_name(run.peer_role));
                        if (run.mapped)
                        {
                            msg(" IDB [%llX, %llX)",
                                static_cast<unsigned long long>(run.mapped->begin),
                                static_cast<unsigned long long>(run.mapped->end));
                        }
                        msg("\n");
                    }
                }
            }
            {
                msg("  ELF %08X IDB %llX: ordinary=%llu delay=%llu rejected-delay=%llu "
                    "overlap=%llu aliases=%llu incomplete=%llu indirect=%llu "
                    "unverified=%llu non-code=%llu data=%llu other-owner=%llu outside=%llu; %s\n",
                    static_cast<unsigned>(row.entry),
                    static_cast<unsigned long long>(row.idb_entry.value_or(BADADDR)),
                    static_cast<unsigned long long>(row.ordinary),
                    static_cast<unsigned long long>(row.delays),
                    static_cast<unsigned long long>(row.rejected_delays),
                    static_cast<unsigned long long>(row.overlap),
                    static_cast<unsigned long long>(row.ordinary_delay_aliases),
                    static_cast<unsigned long long>(row.incomplete),
                    static_cast<unsigned long long>(row.indirect_exits),
                    static_cast<unsigned long long>(row.unverified),
                    static_cast<unsigned long long>(row.non_code),
                    static_cast<unsigned long long>(row.data),
                    static_cast<unsigned long long>(row.other_owner),
                    static_cast<unsigned long long>(row.outside_chunk),
                    row.changed_owner ? "ownership changed" :
                    row.walk_error ? "bounded walk refused" :
                    ee_ida::provisional_contiguous(row) ? "provisional contiguous" : "review required");
                msg("    shared words=%llu unknown owner sets=%llu other retained entries=%llu "
                    "corroborated other entries=%llu\n",
                    static_cast<unsigned long long>(row.shared_words),
                    static_cast<unsigned long long>(row.unknown_owners),
                    static_cast<unsigned long long>(row.other_entries),
                    static_cast<unsigned long long>(row.corroborated_other_entries));
                for (const auto& range : row.linked_ranges)
                {
                    msg("    linked [%llX, %llX)\n",
                        static_cast<unsigned long long>(range.begin),
                        static_cast<unsigned long long>(range.end));
                }
                for (const auto& range : row.mapped_ranges)
                {
                    msg("    verified mapped [%llX, %llX)\n",
                        static_cast<unsigned long long>(range.begin),
                        static_cast<unsigned long long>(range.end));
                }
                for (const auto chunk : row.observed_chunks)
                {
                    msg("    observed chunk start %llX\n", static_cast<unsigned long long>(chunk));
                }
                if (row.walk_error)
                {
                    msg("    walk refusal code %d\n", static_cast<int>(*row.walk_error));
                }
                if (!row.corroborated || !row.exact_return || !row.affine_mapping)
                {
                    msg("    corroborated=%d exact-return=%d affine-mapping=%d\n",
                        static_cast<int>(row.corroborated), static_cast<int>(row.exact_return),
                        static_cast<int>(row.affine_mapping));
                }
            }
        }
        else
        {
            msg("EE replacement inventory refused: invalid entry chunk or aggregate limit.\n");
        }
    }
    else
    {
        msg("EE replacement inventory unavailable: original ELF or entry chunk unavailable.\n");
    }
    if (!chosen_candidate)
    {
        c_candidate_chooser candidates(std::move(subset));
        const auto entry = candidates.choose();
        if (entry < 0 || static_cast<size_t>(entry) >= candidates.get_count())
        {
            return;
        }
        chosen_candidate = candidates.scan().rows.at(static_cast<size_t>(entry));
    }
    const auto& selected = *chosen_candidate;
    c_boundary_observer current_observer;
    if (!ee_ida::belongs_to(current_observer(selected), group.owner))
    {
        warning("Selected ownership changed; repeat the inventory.");
        return;
    }
    const auto file = ee_ida::ee::elf::c_file::open(bytes);
    if (!file)
    {
        warning("Original ELF snapshot cannot be parsed.");
        return;
    }
    const auto flow = ee_ida::inspect_candidate(*file, selected.evidence.address, scan, false);
    if (!flow)
    {
        warning("Selected bounded walk refused (%d). No partial walk.", static_cast<int>(flow.error()));
        return;
    }
    const auto ownership = ee_ida::inspect_walk_ownership(*flow, group.owner, std::ref(current_observer));
    msg("EE shared walk words=%llu, unknown owner sets=%llu.\n",
        static_cast<unsigned long long>(ownership.shared),
        static_cast<unsigned long long>(ownership.unknown_owners));
    msg("EE walk ownership: same=%llu, other=%llu, unowned=%llu, chunk-only=%llu, "
        "unverified=%llu, non-code=%llu, rejected delay observations=%llu. "
        "Shared tails may have additional owners. No database changes.\n",
        static_cast<unsigned long long>(ownership.same_owner),
        static_cast<unsigned long long>(ownership.other_owner),
        static_cast<unsigned long long>(ownership.unowned),
        static_cast<unsigned long long>(ownership.chunk_only),
        static_cast<unsigned long long>(ownership.unverified),
        static_cast<unsigned long long>(ownership.non_code),
        static_cast<unsigned long long>(ownership.delay_observations));
    c_flow_chooser chooser(*flow);
    const auto word = chooser.choose();
    if (word >= 0 && static_cast<size_t>(word) < chooser.get_count())
    {
        const auto ea = chooser.get_ea(static_cast<size_t>(word));
        if (ea != BADADDR)
        {
            jumpto(ea);
        }
    }
}

ee_ida::s_word_state observe_word(const ee_ida::s_candidate& word)
{
    ee_ida::s_word_state result{};
    result.ea = mapped(word);
    if (!result.ea || *result.ea > static_cast<std::uint64_t>(BADADDR) - 4u)
    {
        result.ea.reset();
        return result;
    }
    const auto ea = static_cast<ea_t>(*result.ea);
    for (unsigned i = 0; i < 4u; ++i)
    {
        if (get_func_start(ea + i) != BADADDR || get_fchunk_start(ea + i) != BADADDR)
        {
            result.occupied = true;
        }
    }
    result.code_word = is_code(get_flags(ea)) && get_item_head(ea) == ea &&
        get_item_size(ea) == 4u;
    segment_info_t segment;
    if (get_segment_info(&segment, ea) && (segment.get_perm() & SEGPERM_EXEC) != 0 &&
        segment.end_ea >= ea + 4u)
    {
        result.executable_segment = segment.start_ea;
    }
    return result;
}

void preview_creation(const ee_ida::s_candidate& selected, const ee_ida::s_scan& scan,
    const ee_ida::s_flow_report& report)
{
    const auto preview = ee_ida::preview_function(selected, scan, report);
    if (!preview)
    {
        warning("Function creation refused: %s.", ee_ida::preview_error_name(preview.error()));
        return;
    }
    if (!auto_is_ok())
    {
        warning("Function creation requires completed IDA auto-analysis.");
        return;
    }
    const auto range = ee_ida::verify_preview(*preview, observe_word);
    if (!range)
    {
        warning("Function creation refused: %s.", ee_ida::preview_error_name(range.error()));
        return;
    }
    if (ask_yn(ASKBTN_NO, "Create ONE function at IDB [%llX, %llX), %llu already decoded words? "
        "This is a provisional contiguous walk, not proven ownership. IDA may perform its own "
        "analysis; save a database backup first. No instructions or existing functions will be "
        "explicitly changed by this plugin.",
        static_cast<unsigned long long>(range->begin),
        static_cast<unsigned long long>(range->end),
        static_cast<unsigned long long>(preview->words.size())) != ASKBTN_YES)
    {
        return;
    }
    const auto current = ee_ida::verify_preview(*preview, observe_word);
    if (!auto_is_ok() || !current || *current != *range)
    {
        warning("Database state changed after preview; no creation attempted.");
        return;
    }
    const auto begin = static_cast<ea_t>(range->begin);
    const auto end = static_cast<ea_t>(range->end);
    if (!add_func(begin, end))
    {
        warning("IDA refused the explicit function range. Inspect database state before retrying.");
        return;
    }
    func_entry_info_t info;
    if (!get_func_entry_info(&info, begin) || info.start_ea != begin || info.end_ea != end)
    {
        warning("IDA reported success but the resulting bounds differ. Review or undo manually.");
        return;
    }
    msg("EE reference: created one function [%llX, %llX).\n",
        static_cast<unsigned long long>(range->begin),
        static_cast<unsigned long long>(range->end));
    jumpto(begin);
}

void show_flow(std::span<const std::uint8_t> bytes, const ee_ida::s_scan& scan,
    const ee_ida::s_candidate& selected)
{
    const auto entry = selected.evidence.address;
    const auto file = ee_ida::ee::elf::c_file::open(bytes);
    if (!file)
    {
        warning("Original ELF snapshot cannot be parsed.");
        return;
    }
    const int shared = ask_yn(ASKBTN_NO,
        "Also compute bounded shared memberships across all retained candidates? "
        "This may take longer than a single flow inspection.");
    if (shared == ASKBTN_CANCEL)
    {
        return;
    }
    const auto report = ee_ida::inspect_candidate(*file, entry, scan, shared == ASKBTN_YES);
    if (!report)
    {
        warning("Candidate control-flow inspection refused (%d). No partial walk.",
            static_cast<int>(report.error()));
        return;
    }
    msg("EE flow %08X: %llu ordinary PCs, %llu accepted delay PCs. "
        "Provisional walks, not function ownership.\n",
        static_cast<unsigned>(entry), static_cast<unsigned long long>(report->ordinary),
        static_cast<unsigned long long>(report->delays));
    if (report->relationship_unobserved != 0)
    {
        msg("Shared membership analysis omitted %llu candidate walks; creation preview is unavailable.\n",
            static_cast<unsigned long long>(report->relationship_unobserved));
    }
    if (report->relationship)
    {
        const auto& walk = *report->relationship;
        msg("Shared ordinary=%llu, shared delay=%llu; candidate entry relationships=%llu.\n",
            static_cast<unsigned long long>(walk.shared_ordinary),
            static_cast<unsigned long long>(walk.shared_delays),
            static_cast<unsigned long long>(report->related_entries.size()));
        if (walk.thunk_transfer)
        {
            msg("Provisional %s thunk transfer at %08X.\n",
                walk.thunk_indirect ? "indirect" : "direct",
                static_cast<unsigned>(*walk.thunk_transfer));
        }
        if (walk.thunk_target)
        {
            msg("Thunk mapped target hint: %08X\n", static_cast<unsigned>(*walk.thunk_target));
        }
        if (walk.thunk_slot)
        {
            msg("Thunk linked slot: %08X\n", static_cast<unsigned>(*walk.thunk_slot));
        }
        if (walk.thunk_linked_raw)
        {
            msg("Thunk linked raw word: %08X\n", static_cast<unsigned>(*walk.thunk_linked_raw));
        }
        if (walk.thunk_linked_target)
        {
            msg("Thunk linked target hint: %08X\n", static_cast<unsigned>(*walk.thunk_linked_target));
        }
    }
    else if (report->relationships_requested)
    {
        msg("Shared memberships unavailable: candidate not retained or relationship budget refused.\n");
    }
    for (const auto& relation : report->related_entries)
    {
        msg("Candidate relation %08X -> %08X (%s).\n", static_cast<unsigned>(relation.from),
            static_cast<unsigned>(relation.to),
            relation.kind == ee_ida::analysis::e_entry_relation::ordinary_entry ? "ordinary" : "delay");
    }
    c_flow_chooser chooser(*report);
    const auto row = chooser.choose();
    if (row >= 0 && static_cast<size_t>(row) < chooser.get_count())
    {
        const auto ea = chooser.get_ea(static_cast<size_t>(row));
        if (ea != BADADDR)
        {
            jumpto(ea);
        }
    }
    if (shared == ASKBTN_YES && ask_yn(ASKBTN_NO,
            "Preview creation of the original selected entry as one contiguous function?") == ASKBTN_YES)
    {
        preview_creation(selected, scan, *report);
    }
}

std::vector<std::uint8_t> read_file(const char* path)
{
    std::ifstream stream(std::filesystem::u8path(path), std::ios::binary | std::ios::ate);
    if (!stream)
    {
        return {};
    }
    const auto size = stream.tellg();
    if (size <= 0 || size > static_cast<std::streamoff>(ee_ida::max_file_bytes))
    {
        return {};
    }
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    stream.seekg(0);
    stream.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!stream)
    {
        return {};
    }
    return bytes;
}

class c_wait_box final
{
public:
    c_wait_box()
    {
        show_wait_box("HIDECANCEL\nAnalysing linked ELF entry evidence...");
    }

    ~c_wait_box()
    {
        hide_wait_box();
    }

    c_wait_box(const c_wait_box&) = delete;
    c_wait_box& operator=(const c_wait_box&) = delete;
};

constexpr int indirect_widths[] = {18, 12, 12, 12, 12, 12, 12, 22, 16, 24, 12, 12, 12, 12, 12};
constexpr const char* indirect_headers[] =
{
    "Kind", "Start", "Jump PC", "Slot VA", "Raw word", "Target VA", "Relative base",
    "Target status", "Target IDB EA", "Entry disposition", "Load total", "Switch total",
    "Pointer total", "Array total", "Family total"
};

class c_indirect_chooser final : public chooser_t
{
public:
    explicit c_indirect_chooser(const ee_ida::s_indirect_report& report)
        : chooser_t(CH_MODAL | CH_KEEP | CH_QFLT, 15, indirect_widths, indirect_headers,
            "Emotion Engine: linked indirect observations"), m_report(report)
    {
    }

    size_t idaapi get_count() const override
    {
        return m_report.rows.size();
    }

    void idaapi get_row(qstrvec_t* out, int* icon, chooser_item_attrs_t*, size_t n) const override
    {
        const auto& row = m_report.rows.at(n);
        out->resize(15);
        (*out)[0] = ee_ida::indirect_kind_name(row.kind);
        (*out)[1].sprnt("%08X", static_cast<unsigned>(row.start));
        (*out)[2].sprnt("%08X", static_cast<unsigned>(row.jump_pc));
        (*out)[3].sprnt("%08X", static_cast<unsigned>(row.slot.slot_address));
        (*out)[4].sprnt("%08X", static_cast<unsigned>(row.slot.raw));
        (*out)[5] = "";
        (*out)[6] = "";
        if (row.slot.target)
        {
            (*out)[5].sprnt("%08X", static_cast<unsigned>(*row.slot.target));
        }
        if (row.relative_base)
        {
            (*out)[6].sprnt("%08X", static_cast<unsigned>(*row.relative_base));
        }
        (*out)[7] = ee_ida::analysis::table_target_status_name(row.slot.status).data();
        (*out)[8] = "unverified";
        const auto target_ea = mapped(row.target_word);
        if (target_ea)
        {
            (*out)[8].sprnt("%llX", static_cast<unsigned long long>(*target_ea));
        }
        for (size_t i = 9; i < 15; ++i)
        {
            (*out)[i] = "";
        }
        if (row.target_index)
        {
            const auto& target = m_report.targets.records.at(*row.target_index);
            (*out)[9] = target.entry_disposition
                ? ee_ida::analysis::entry_disposition_name(*target.entry_disposition).data()
                : "outside entry audit";
            (*out)[10].sprnt("%llu", static_cast<unsigned long long>(target.loaded_slots));
            (*out)[11].sprnt("%llu", static_cast<unsigned long long>(target.switch_slots));
            (*out)[12].sprnt("%llu", static_cast<unsigned long long>(target.raw_pointer_slots));
            (*out)[13].sprnt("%llu", static_cast<unsigned long long>(target.array_slots));
            (*out)[14].sprnt("%llu", static_cast<unsigned long long>(target.family_slots));
        }
        if (icon != nullptr)
        {
            *icon = -1;
        }
    }

    ea_t idaapi get_ea(size_t n) const override
    {
        const auto address = mapped(m_report.rows.at(n).source_word);
        return address ? static_cast<ea_t>(*address) : BADADDR;
    }

private:
    const ee_ida::s_indirect_report& m_report;
};

void show_indirect(std::span<const std::uint8_t> bytes, const ee_ida::s_scan& scan)
{
    const auto file = ee_ida::ee::elf::c_file::open(bytes);
    if (!file)
    {
        warning("Original ELF snapshot cannot be parsed.");
        return;
    }
    std::expected<ee_ida::s_indirect_report, ee_ida::analysis::e_discovery_error> report;
    {
        const c_wait_box wait;
        report = ee_ida::inspect_indirect(*file, scan);
    }
    if (!report)
    {
        warning("Indirect evidence scan refused (%d). No partial report.", static_cast<int>(report.error()));
        return;
    }
    msg("EE indirect: %llu linked loads, %llu absolute switches, %llu relative switches; "
        "%llu mapped and %llu invalid slots; %llu distinct targets, %llu outside entry audit.\n",
        static_cast<unsigned long long>(report->linked_loads),
        static_cast<unsigned long long>(report->absolute_switches),
        static_cast<unsigned long long>(report->relative_switches),
        static_cast<unsigned long long>(report->targets.mapped_slots),
        static_cast<unsigned long long>(report->targets.invalid_slots),
        static_cast<unsigned long long>(report->targets.records.size()),
        static_cast<unsigned long long>(report->targets.additional_targets));
    if (report->rows.empty())
    {
        info("No bounded linked indirect transfer observations.");
        return;
    }
    c_indirect_chooser chooser(*report);
    const auto chosen = chooser.choose();
    if (chosen < 0 || static_cast<size_t>(chosen) >= chooser.get_count())
    {
        return;
    }
    const auto& row = report->rows.at(static_cast<size_t>(chosen));
    const auto action = choose_action(ee_ida::e_action_dialog::indirect_navigation);
    if (action != ASKBTN_YES && action != ASKBTN_NO)
    {
        return;
    }
    const auto ea = mapped(action == ASKBTN_YES ? row.target_word : row.slot_word);
    if (!ea)
    {
        warning("Selected word has no matching initialized IDB mapping.");
        return;
    }
    jumpto(static_cast<ea_t>(*ea));
}

constexpr int instruction_widths[] = {16, 12, 14, 12, 26, 48, 24, 12, 64, 48, 10};
constexpr const char* instruction_headers[] =
{
    "IDB EA", "Guest PC", "Domain", "Raw", "Selector", "Reference instruction",
    "Support", "VU controls", "Operands / access", "Effect hints", "Review"
};

class c_instruction_chooser final : public chooser_t
{
public:
    explicit c_instruction_chooser(const ee_ida::s_instruction_report& report)
        : chooser_t(CH_MODAL | CH_KEEP | CH_QFLT, 11, instruction_widths, instruction_headers,
            "Emotion Engine: instruction inspection"), m_report(report)
    {
    }

    size_t idaapi get_count() const override
    {
        return m_report.rows.size();
    }

    void idaapi get_row(qstrvec_t* out, int* icon, chooser_item_attrs_t*, size_t n) const override
    {
        namespace ee = ee_ida::ee;
        const auto& row = m_report.rows.at(n);
        const auto& decoded = row.disassembly.decoded;
        out->resize(11);
        (*out)[0].sprnt("%llX", static_cast<unsigned long long>(row.ea));
        (*out)[1].sprnt("%08X", static_cast<unsigned>(row.pc));
        (*out)[2] = decoded.instruction ? ee::domain_name(decoded.instruction->domain).data()
            : decoded.status == ee::e_selector_status::literal ? "literal" : "unknown";
        (*out)[3].sprnt("%08X", static_cast<unsigned>(decoded.raw));
        (*out)[4] = ee::selector_status_name(decoded.status).data();
        (*out)[5] = row.disassembly.text.c_str();
        (*out)[6] = "";
        (*out)[7] = "";
        (*out)[8] = ee_ida::instruction_operands_text(decoded).c_str();
        (*out)[9] = "";
        (*out)[10] = "";
        if (row.pair_controls)
        {
            (*out)[7].sprnt("%02X", static_cast<unsigned>(*row.pair_controls));
        }
        if (decoded.instruction)
        {
            (*out)[6] = ee::support_status_name(ee::observed_support(*decoded.instruction, decoded.raw)).data();
            (*out)[9] = std::string(decoded.instruction->effect_hints).c_str();
            (*out)[10] = decoded.instruction->review_required ? "yes" : "no";
        }
        if (icon != nullptr)
        {
            *icon = -1;
        }
    }

    ea_t idaapi get_ea(size_t n) const override
    {
        const auto& row = m_report.rows.at(n);
        return ee_ida::instruction_snapshot_matches(row, read_byte)
            ? static_cast<ea_t>(row.ea) : BADADDR;
    }

private:
    const ee_ida::s_instruction_report& m_report;
};

void show_instructions()
{
    namespace ee = ee_ida::ee;
    auto mode = ee_ida::e_instruction_mode::ee;
    const auto domain = choose_action(ee_ida::e_action_dialog::instruction_domain);
    if (domain == ASKBTN_CANCEL)
    {
        return;
    }
    if (domain == ASKBTN_NO)
    {
        const auto unit = choose_action(ee_ida::e_action_dialog::vu_unit);
        if (unit == ASKBTN_CANCEL)
        {
            return;
        }
        mode = unit == ASKBTN_YES ? ee_ida::e_instruction_mode::vu0 : ee_ida::e_instruction_mode::vu1;
    }
    const bool scalar = mode == ee_ida::e_instruction_mode::ee;
    ea_t start = get_screen_ea();
    if (start == BADADDR)
    {
        start = 0;
    }
    if (!ask_addr(&start, "First initialized IDB byte (word aligned)"))
    {
        return;
    }
    sval_t count = 1;
    if (!ask_long(&count, scalar ? "Number of EE words (1-4096)" : "Number of VU pairs (1-4096)") ||
        count < 1 || count > static_cast<sval_t>(ee_ida::max_instruction_records))
    {
        return;
    }
    ea_t pc = scalar && start <= 0xffffffffULL ? start : 0;
    if (!ask_addr(&pc, scalar ? "Explicit linked EE PC (confirm or correct for rebased IDB)"
                            : "Explicit VU micro-memory BYTE PC (not the IDB address)") ||
        pc > 0xffffffffULL)
    {
        return;
    }
    const auto report = ee_ida::inspect_instructions(mode, start,
        static_cast<std::size_t>(count), static_cast<std::uint32_t>(pc), read_byte);
    if (!report)
    {
        warning("Instruction range refused (%d): invalid alignment, guest extent, budget or missing byte.",
            static_cast<int>(report.error()));
        return;
    }
    c_instruction_chooser chooser(*report);
    const auto chosen = chooser.choose();
    if (chosen < 0 || static_cast<size_t>(chosen) >= chooser.get_count())
    {
        return;
    }
    const auto& row = report->rows.at(static_cast<size_t>(chosen));
    if (!ee_ida::instruction_snapshot_matches(row, read_byte))
    {
        warning("The selected IDB word or pair changed after inspection.");
        return;
    }
    msg("EE reference instruction metadata: %s\n",
        ee::disassembly_json(row.disassembly, row.pc).c_str());
    if (row.pair_controls)
    {
        msg("VU upper control bits (I/E/M/D/T): %02X\n", static_cast<unsigned>(*row.pair_controls));
    }
    jumpto(static_cast<ea_t>(row.ea));
}

constexpr int reference_widths[] = {24, 30, 22, 44, 90};
constexpr const char* reference_headers[] = {"Category", "Name", "Location / size", "Evidence", "Details"};

class c_reference_chooser final : public chooser_t
{
public:
    explicit c_reference_chooser(const std::vector<ee_ida::s_reference_row>& rows)
        : chooser_t(CH_MODAL | CH_KEEP | CH_QFLT, 5, reference_widths, reference_headers,
            "Emotion Engine: reference metadata"), m_rows(rows)
    {
    }

    size_t idaapi get_count() const override
    {
        return m_rows.size();
    }

    void idaapi get_row(qstrvec_t* out, int* icon, chooser_item_attrs_t*, size_t n) const override
    {
        const auto& row = m_rows.at(n);
        out->resize(5);
        (*out)[0] = row.category.c_str();
        (*out)[1] = row.name.c_str();
        (*out)[2] = row.location.c_str();
        (*out)[3] = row.evidence.c_str();
        (*out)[4] = row.details.c_str();
        if (icon != nullptr)
        {
            *icon = -1;
        }
    }

private:
    const std::vector<ee_ida::s_reference_row>& m_rows;
};

void show_reference()
{
    const auto mode = choose_action(ee_ida::e_action_dialog::reference_kind);
    if (mode == ASKBTN_CANCEL)
    {
        return;
    }
    const auto rows = mode == ASKBTN_YES ? ee_ida::hardware_reference() : ee_ida::abi_reference();
    c_reference_chooser chooser(rows);
    const auto chosen = chooser.choose();
    if (chosen < 0 || static_cast<size_t>(chosen) >= chooser.get_count())
    {
        return;
    }
    const auto& row = rows.at(static_cast<size_t>(chosen));
    msg("EE reference: %s | %s | %s | %s | %s\n", row.category.c_str(), row.name.c_str(),
        row.location.c_str(), row.evidence.c_str(), row.details.c_str());
    if (!row.layout)
    {
        return;
    }
    std::optional<ee_ida::ee::s_u128> value;
    const auto decode = ask_yn(ASKBTN_NO, "Interpret explicitly selected initialized static IDB bytes "
        "using this layout? No live hardware access.");
    if (decode == ASKBTN_CANCEL)
    {
        return;
    }
    if (decode == ASKBTN_YES)
    {
        ea_t start = get_screen_ea();
        if (start == BADADDR)
        {
            start = 0;
        }
        if (!ask_addr(&start, "First byte of caller-selected little-endian register value"))
        {
            return;
        }
        value = ee_ida::read_layout_value(*row.layout, start, read_byte);
        if (!value)
        {
            warning("Register value unavailable: invalid width or missing initialized byte.");
            return;
        }
    }
    const auto fields = ee_ida::field_reference(*row.layout, value);
    c_reference_chooser field_chooser(fields);
    field_chooser.choose();
}

constexpr int cross_widths[] = {12, 12, 10, 20, 36, 18};
constexpr const char* cross_headers[] =
{
    "Local ELF VA", "Donor ELF VA", "Words", "Match", "Donor symbol", "Rename preview"
};

class c_cross_chooser final : public chooser_t
{
public:
    c_cross_chooser(const ee_ida::s_cross_report& report, const ee_ida::s_donor_names& names)
        : chooser_t(CH_MODAL | CH_KEEP | CH_QFLT, 6, cross_widths, cross_headers,
            "Emotion Engine: cross-build candidate matches"), m_report(report), m_names(names)
    {
    }

    size_t idaapi get_count() const override
    {
        return m_report.matches.size();
    }

    void idaapi get_row(qstrvec_t* out, int* icon, chooser_item_attrs_t*, size_t n) const override
    {
        const auto& row = m_report.matches.at(n);
        const auto name = ee_ida::unique_donor_name(m_names, row.donor);
        out->resize(6);
        (*out)[0].sprnt("%08X", static_cast<unsigned>(row.local));
        (*out)[1].sprnt("%08X", static_cast<unsigned>(row.donor));
        (*out)[2].sprnt("%llu", static_cast<unsigned long long>(row.words));
        (*out)[3] = row.exact ? "exact words + shape" : "normalized shape";
        (*out)[4] = name ? name->c_str() : "";
        (*out)[5] = row.rename_candidate && name ? "eligible to preview" : "read only";
        if (icon != nullptr)
        {
            *icon = -1;
        }
    }

private:
    const ee_ida::s_cross_report& m_report;
    const ee_ida::s_donor_names& m_names;
};

void show_cross_build(std::span<const std::uint8_t> bytes, const ee_ida::s_scan& scan)
{
    const auto path = ask_file(false, "*.elf", "Select a separate linked donor PS2 ELF");
    if (path == nullptr)
    {
        return;
    }
    const auto donor_bytes = read_file(path);
    const auto local_file = ee_ida::ee::elf::c_file::open(bytes);
    const auto donor_file = ee_ida::ee::elf::c_file::open(donor_bytes);
    if (!local_file || !donor_file || ee_ida::sha256(bytes) == ee_ida::sha256(donor_bytes))
    {
        warning("Cross-build comparison requires two different valid linked ELF images.");
        return;
    }
    const auto donor_scan = ee_ida::scan(donor_bytes);
    if (!donor_scan)
    {
        warning("Donor discovery refused.");
        return;
    }
    std::expected<ee_ida::s_comparison_inventory, ee_ida::analysis::e_discovery_error> local, donor;
    {
        const c_wait_box wait;
        local = ee_ida::comparison_inventory(*local_file, scan);
        donor = ee_ida::comparison_inventory(*donor_file, *donor_scan);
    }
    if (!local || !donor)
    {
        warning("Cross-build comparison refused; no partial inventory.");
        return;
    }
    const auto report = ee_ida::compare_inventories(*local, *donor);
    const auto names = ee_ida::donor_names(*donor_file);
    const ee_ida::s_donor_names empty{};
    const auto& available_names = names ? *names : empty;
    msg("EE comparison: eligible local=%llu donor=%llu; limited local=%llu donor=%llu; "
        "incomplete local=%llu donor=%llu; one-to-one=%llu ambiguous groups=%llu "
        "unmatched local groups=%llu. Uniqueness is relative to eligible candidates only.\n",
        static_cast<unsigned long long>(local->eligible), static_cast<unsigned long long>(donor->eligible),
        static_cast<unsigned long long>(local->limited), static_cast<unsigned long long>(donor->limited),
        static_cast<unsigned long long>(local->incomplete), static_cast<unsigned long long>(donor->incomplete),
        static_cast<unsigned long long>(report.matches.size()),
        static_cast<unsigned long long>(report.ambiguous_groups),
        static_cast<unsigned long long>(report.unmatched_local_groups));
    if (report.matches.empty())
    {
        info("No one-to-one candidate matches in the bounded inventory.");
        return;
    }
    c_cross_chooser chooser(report, available_names);
    const auto chosen = chooser.choose();
    if (chosen < 0 || static_cast<size_t>(chosen) >= chooser.get_count())
    {
        return;
    }
    const auto& match = report.matches.at(static_cast<size_t>(chosen));
    const auto name = ee_ida::unique_donor_name(available_names, match.donor);
    const auto flow = ee_ida::inspect_candidate(*local_file, match.local, scan, false);
    if (!flow)
    {
        warning("Selected local walk unavailable.");
        return;
    }
    const auto verify = [&]() -> std::optional<ea_t>
    {
        std::optional<std::uint64_t> entry;
        for (const auto& row : flow->rows)
        {
            const auto address = mapped(row.candidate);
            if (!address)
            {
                return {};
            }
            if (!row.parent && row.candidate.evidence.address == match.local)
            {
                entry = address;
            }
        }
        if (!entry)
        {
            return {};
        }
        const auto ea = static_cast<ea_t>(*entry);
        if (get_func_start(ea) != ea)
        {
            return {};
        }
        for (const auto& row : flow->rows)
        {
            const auto address = mapped(row.candidate);
            if (!address || get_func_start(static_cast<ea_t>(*address)) != ea)
            {
                return {};
            }
        }
        return ea;
    };
    const auto address = verify();
    if (!address)
    {
        warning("Local walk does not match one existing IDB function; no rename.");
        return;
    }
    jumpto(*address);
    if (!match.rename_candidate || !name)
    {
        return;
    }
    const auto can_rename = [&](ea_t ea)
    {
        return auto_is_ok() && !has_user_name(get_flags(ea)) &&
            get_name_ea(BADADDR, name->c_str()) == BADADDR;
    };
    if (!can_rename(*address))
    {
        warning("Name migration refused: existing user name, name collision or busy analysis.");
        return;
    }
    if (ask_yn(ASKBTN_NO, "Rename ONE existing function at %llX to %s? "
        "Exact eligible walk match, not proven semantic identity. Save an IDB backup first.",
        static_cast<unsigned long long>(*address), name->c_str()) != ASKBTN_YES)
    {
        return;
    }
    const auto current = verify();
    if (!current || *current != *address || !can_rename(*current))
    {
        warning("Database changed after preview; no rename attempted.");
        return;
    }
    if (!set_name(*current, name->c_str(), SN_CHECK | SN_NON_AUTO | SN_NOWARN))
    {
        warning("IDA refused the exact symbol name.");
        return;
    }
    msg("EE reference: applied selected donor name %s.\n", name->c_str());
}

// IDA's processor short name identifies the selected variant, not the
// processor family (e.g. little-endian R5900 is not necessarily "mips").
constexpr bool supported_processor(int family, bool big_endian)
{
    return family == PLFM_MIPS && !big_endian;
}

static_assert(supported_processor(PLFM_MIPS, false));
static_assert(!supported_processor(PLFM_MIPS, true));
static_assert(!supported_processor(PLFM_386, false));

class c_analysis_listener final : public event_listener_t
{
public:
    c_analysis_listener(ee_ida::c_analysis_trace& trace, bool processor)
        : m_trace(trace), m_processor(processor)
    {
    }

    ssize_t idaapi on_event(ssize_t code, va_list) override
    {
        using event = ee_ida::e_analysis_event;
        if (m_processor)
        {
            switch (code)
            {
            case processor_t::ev_newfile: m_trace.record(event::new_file); break;
            case processor_t::ev_oldfile: m_trace.record(event::old_file); break;
            case processor_t::ev_may_be_func: m_trace.record(event::may_be_func); break;
            case processor_t::ev_function_bounds: m_trace.record(event::function_bounds); break;
            case processor_t::ev_is_switch: m_trace.record(event::is_switch); break;
            case processor_t::ev_auto_queue_empty: m_trace.record(event::queue_empty); break;
            default: break;
            }
        }
        else
        {
            switch (code)
            {
            case idb_event::auto_empty: m_trace.record(event::auto_empty); break;
            case idb_event::auto_empty_finally: m_trace.record(event::auto_empty_finally); break;
            default: break;
            }
        }
        return 0;
    }

private:
    ee_ida::c_analysis_trace& m_trace;
    bool m_processor;
};

class c_plugin final : public plugmod_t
{
public:
    c_plugin() : m_processor_listener(m_trace, true), m_database_listener(m_trace, false)
    {
        const auto* processor = get_ph();
        if (processor != nullptr && processor->id == PLFM_MIPS)
        {
            m_processor_hook = hook_event_listener(HT_IDP, &m_processor_listener, &PLUGIN);
            m_database_hook = hook_event_listener(HT_IDB, &m_database_listener, &PLUGIN);
            if (m_processor_hook && m_database_hook)
            {
                m_trace.record(ee_ida::e_analysis_event::attached);
            }
            else
            {
                detach_trace();
            }
        }
    }

    ~c_plugin() override
    {
        detach_trace();
    }

private:
    void detach_trace()
    {
        if (m_processor_hook)
        {
            remove_event_listener(&m_processor_listener);
            m_processor_hook = false;
        }
        if (m_database_hook)
        {
            remove_event_listener(&m_database_listener);
            m_database_hook = false;
        }
    }

    void report_trace() const
    {
        msg("EE analysis trace: processor hook=%d database hook=%d retained=%llu omitted=%llu; read only.\\n",
            static_cast<int>(m_processor_hook), static_cast<int>(m_database_hook),
            static_cast<unsigned long long>(m_trace.size()),
            static_cast<unsigned long long>(m_trace.omitted()));
        for (std::size_t i = 0; i < m_trace.counts().size(); ++i)
        {
            msg("  %s: %llu\\n", ee_ida::analysis_event_name(static_cast<ee_ida::e_analysis_event>(i)),
                static_cast<unsigned long long>(m_trace.counts()[i]));
        }
        for (std::size_t i = 0; i < m_trace.size(); ++i)
        {
            msg("  event %llu: %s\\n", static_cast<unsigned long long>(i),
                ee_ida::analysis_event_name(m_trace.events()[i]));
        }
    }

    ee_ida::c_analysis_trace m_trace;
    c_analysis_listener m_processor_listener;
    c_analysis_listener m_database_listener;
    bool m_processor_hook = false;
    bool m_database_hook = false;

public:
    bool idaapi run(size_t) override
    {
        try
        {
            const auto* processor = get_ph();
            const auto family = processor != nullptr ? processor->id : -1;
            const auto big_endian = inf_is_be();
            if (!supported_processor(family, big_endian))
            {
                const auto name = inf_get_procname();
                warning("Emotion Engine Reference requires a little-endian MIPS database. "
                    "Current processor: %s, family: %d, big endian: %s.",
                    name.c_str(), static_cast<int>(family), big_endian ? "yes" : "no");
                return false;
            }
            report_trace();
            const auto task = choose_action(ee_ida::e_action_dialog::operation);
            if (task == ASKBTN_NO)
            {
                const auto view = choose_action(ee_ida::e_action_dialog::reference_view);
                if (view == ASKBTN_YES)
                {
                    show_instructions();
                }
                else if (view == ASKBTN_NO)
                {
                    show_reference();
                }
                return true;
            }
            if (task != ASKBTN_YES)
            {
                return true;
            }
            char path[4096]{};
            get_input_file_path(path, sizeof(path));
            const char* selected = ask_file(false, path, "Select the original linked PS2 ELF");
            if (selected == nullptr)
            {
                return false;
            }
            const auto bytes = read_file(selected);
            if (bytes.empty())
            {
                warning("Cannot read the selected ELF within the file budget.");
                return false;
            }
            ee_ida::t_digest digest{};
            const auto recorded = retrieve_input_file_sha256(digest.data())
                ? std::optional(digest) : std::nullopt;
            const auto identity = ee_ida::verify_identity(
                bytes, retrieve_input_file_size(), recorded);
            if (identity != ee_ida::e_identity::match)
            {
                warning("ELF identity verification refused (%d): missing input digest, "
                        "different file size or different SHA-256.",
                        static_cast<int>(identity));
                return false;
            }
            std::expected<ee_ida::s_scan, ee_ida::e_scan_error> result;
            {
                const c_wait_box wait;
                result = ee_ida::scan(bytes);
            }
            if (!result)
            {
                warning("Emotion Engine Reference: invalid, unsupported or over-budget ELF (%d).",
                        static_cast<int>(result.error()));
                return false;
            }
            msg("EE reference: %llu retained, %llu withheld, %llu conflicting. "
                "Original ELF SHA-256 and size match; IDB navigation additionally checks each word.\n",
                static_cast<unsigned long long>(result->retained),
                static_cast<unsigned long long>(result->withheld),
                static_cast<unsigned long long>(result->conflicts));
            const auto mode = choose_action(ee_ida::e_action_dialog::elf_view);
            if (mode == ASKBTN_NO)
            {
                const auto view = choose_action(ee_ida::e_action_dialog::other_elf_view);
                if (view == ASKBTN_YES)
                {
                    show_indirect(bytes, *result);
                }
                else if (view == ASKBTN_NO)
                {
                    show_cross_build(bytes, *result);
                }
                return true;
            }
            if (mode != ASKBTN_YES)
            {
                return true;
            }
            const auto entry_view = choose_action(ee_ida::e_action_dialog::entry_views);
            if (entry_view == ASKBTN_NO)
            {
                show_boundaries(bytes, *result);
                return true;
            }
            if (entry_view != ASKBTN_YES)
            {
                return true;
            }
            if (result->rows.empty())
            {
                info("No provisional entry candidates.");
                return true;
            }
            c_candidate_chooser chooser(std::move(*result));
            const auto row = chooser.choose();
            if (row >= 0 && static_cast<size_t>(row) < chooser.get_count())
            {
                const auto index = static_cast<size_t>(row);
                const int action = choose_action(ee_ida::e_action_dialog::entry_action);
                if (action == ASKBTN_YES)
                {
                    show_flow(bytes, chooser.scan(), chooser.scan().rows.at(index));
                    return true;
                }
                if (action != ASKBTN_NO)
                {
                    return true;
                }
                const auto address = chooser.get_ea(index);
                if (address != BADADDR)
                {
                    jumpto(address);
                }
                else
                {
                    warning("Selected word does not match an initialized IDB file mapping.");
                }
            }
            return true;
        }
        catch (const std::exception& error)
        {
            warning("Emotion Engine Reference: %s", error.what());
            return false;
        }
        catch (...)
        {
            warning("Emotion Engine Reference: unexpected analysis failure.");
            return false;
        }
    }
};

plugmod_t* idaapi init()
{
    return new c_plugin;
}
}

plugin_t PLUGIN =
{
    IDP_INTERFACE_VERSION,
    PLUGIN_MULTI | PLUGIN_PROC,
    init,
    nullptr,
    nullptr,
    "Browse PS2 ELF discovery evidence and optionally create one reviewed function",
    nullptr,
    "Emotion Engine Reference: discovery",
    nullptr
};
