#pragma once

#include "reconstruction_snapshot.hpp"

namespace ee_ida
{
enum class e_reconstruction_refusal
{
    snapshot_unavailable, snapshot_changed, identity, chunks, candidate_count,
    candidate_conflict, coverage, partition, word_state, segment, cross_reference
};

inline const char* reconstruction_refusal_name(e_reconstruction_refusal value)
{
    using enum e_reconstruction_refusal;
    switch (value)
    {
    case snapshot_unavailable: return "complete scoped snapshot unavailable";
    case snapshot_changed: return "observations changed during review";
    case identity: return "stored input identity or owner mismatch";
    case chunks: return "not one exclusive entry chunk";
    case candidate_count: return "fewer than two replacement candidates";
    case candidate_conflict: return "incomplete, weak, overlapping or competing candidate";
    case coverage: return "uncovered or conflicting code bytes";
    case partition: return "ranges do not exactly partition the original entry chunk";
    case word_state: return "missing bytes/mapping or invalid instruction/ownership";
    case segment: return "replacement crosses or leaves executable segment";
    case cross_reference: return "non-call code reference crosses a proposed boundary or targets its interior";
    }
    return "unknown";
}

struct s_reconstruction_review
{
    std::vector<e_reconstruction_refusal> refusals;
    std::vector<s_idb_range> ranges;
    std::size_t named = 0, typed = 0, commented = 0, user_xrefs = 0;
    bool reviewable() const { return refusals.empty(); }
};

// Initial conservative policy for a reviewed *proposal*, not permission to
// mutate. Retain all candidates and refuse instead of choosing a winner.
template<typename t_is_call>
s_reconstruction_review review_reconstruction(const s_replacement_plan& plan,
    const s_reconstruction_snapshot* before, const s_reconstruction_snapshot* after,
    bool identity_matches, t_is_call is_call)
{
    using enum e_reconstruction_refusal;
    s_reconstruction_review result{};
    const auto refuse = [&](e_reconstruction_refusal reason)
    {
        if (std::find(result.refusals.begin(), result.refusals.end(), reason) == result.refusals.end())
        {
            result.refusals.push_back(reason);
        }
    };
    if (!before || !after)
    {
        refuse(snapshot_unavailable);
        return result;
    }
    if (compare_snapshots(*before, *after) != e_snapshot_change::unchanged)
    {
        refuse(snapshot_changed);
        return result;
    }
    if (!identity_matches || after->owner != plan.owner)
    {
        refuse(identity);
    }
    if (after->chunks.size() != 1 || !after->chunks.front().entry ||
        after->chunks.front().range != plan.entry_chunk ||
        after->chunks.front().owners != std::vector<std::uint64_t>{plan.owner} ||
        after->chunks.front().primary != plan.owner)
    {
        refuse(chunks);
    }
    const auto begin = plan.entry_chunk.begin, end = plan.entry_chunk.end;
    if (begin != plan.owner || end <= begin || (begin & 3u) != 0 || (end & 3u) != 0 ||
        end - begin > max_file_bytes)
    {
        refuse(partition);
        return result;
    }
    if (plan.candidates.size() < 2 || plan.candidates.size() > max_plan_candidates)
    {
        refuse(candidate_count);
    }
    if (plan.uncovered_bytes != 0 || plan.covered_bytes != end - begin ||
        plan.code_bytes != end - begin || plan.overlapping_words != 0)
    {
        refuse(coverage);
    }
    for (const auto& row : plan.candidates)
    {
        if (!provisional_contiguous(row) || row.mapped_ranges.size() != 1 || !row.idb_entry)
        {
            refuse(candidate_conflict);
            continue;
        }
        const auto range = row.mapped_ranges.front();
        const auto linked = row.linked_ranges.front();
        if (range.begin != *row.idb_entry || range.end <= range.begin ||
            range.begin < begin || range.end > end ||
            (range.begin & 3u) != 0 || (range.end & 3u) != 0 ||
            linked.end <= linked.begin || linked.end - linked.begin != range.end - range.begin ||
            row.members.size() != (range.end - range.begin) / 4u ||
            row.ordinary + row.delays != row.members.size())
        {
            refuse(partition);
            continue;
        }
        result.ranges.push_back(range);
    }
    std::sort(result.ranges.begin(), result.ranges.end(),
        [](const auto& a, const auto& b) { return a.begin < b.begin; });
    auto next = begin;
    for (const auto& range : result.ranges)
    {
        if (range.begin != next)
        {
            refuse(partition);
        }
        next = range.end;
    }
    if (next != end || result.ranges.size() != plan.candidates.size())
    {
        refuse(partition);
    }
    if (after->words.size() != (end - begin) / 4u)
    {
        refuse(word_state);
    }
    std::optional<s_idb_range> segment_range;
    next = begin;
    for (const auto& word : after->words)
    {
        if (word.ea != next || word.item_head != word.ea || word.item_size != 4 ||
            !word.code_word || !word.offsets[0] ||
            *word.offsets[0] > UINT64_MAX - 3u)
        {
            refuse(word_state);
        }
        for (unsigned i = 0; i < 4u; ++i)
        {
            if (!word.bytes[i] || !word.offsets[i] || !word.offsets[0] ||
                *word.offsets[0] > UINT64_MAX - 3u ||
                *word.offsets[i] != *word.offsets[0] + i ||
                word.owners[i] != plan.owner || word.chunks[i] != plan.owner)
            {
                refuse(word_state);
            }
        }
        if (!word.executable || !word.segment || word.segment->begin > word.ea ||
            word.ea > UINT64_MAX - 4u || word.segment->end < word.ea + 4u ||
            (segment_range && segment_range != word.segment))
        {
            refuse(segment);
        }
        if (!segment_range)
        {
            segment_range = word.segment;
        }
        result.named += word.name.empty() ? 0u : 1u;
        result.typed += word.typed ? 1u : 0u;
        result.commented += word.comment.empty() && word.repeatable.empty() ? 0u : 1u;
        next += 4u;
    }
    const auto range_at = [&](std::uint64_t ea) -> const s_idb_range*
    {
        const auto found = std::upper_bound(result.ranges.begin(), result.ranges.end(), ea,
            [](std::uint64_t address, const s_idb_range& range) { return address < range.begin; });
        if (found == result.ranges.begin() || ea >= std::prev(found)->end)
        {
            return nullptr;
        }
        return &*std::prev(found);
    };
    for (const auto& ref : after->references)
    {
        result.user_xrefs += ref.user ? 1u : 0u;
        if (!ref.code)
        {
            continue;
        }
        const auto* from = range_at(ref.from);
        const auto* to = range_at(ref.to);
        if (from != to && (!is_call(ref.type) || (to && ref.to != to->begin)))
        {
            refuse(cross_reference);
        }
    }
    return result;
}
}
