"""Render version-1 discovery observations as Graphviz DOT, without Graphviz."""
import argparse
import json
import sys
from pathlib import Path

from ccc.function_hints import read_bounded

MAX_INPUT = 256 * 1024 * 1024
MAX_NODES = 100000
MAX_EDGES = 250000


def uint32(value):
    if type(value) is not int or not 0 <= value <= 0xffffffff:
        raise ValueError("expected uint32")
    return value


def hx(value):
    return "unknown" if value is None else f"0x{uint32(value):08X}"


def offset(value):
    if type(value) is not int or not -(1 << 31) <= value <= 0xffffffff:
        raise ValueError("invalid offset")
    return f"{'-' if value < 0 else '+'}0x{abs(value):X}"


def quote(value):
    return json.dumps(str(value), ensure_ascii=True)


class Dot:
    def __init__(self, title, max_nodes, max_edges):
        self.title = title
        self.nodes = {}
        self.edges = []
        self.max_nodes = max_nodes
        self.max_edges = max_edges

    def node(self, key, label, shape="box", style="solid"):
        if key not in self.nodes:
            if len(self.nodes) >= self.max_nodes:
                raise ValueError("DOT node limit exceeded; narrow the graph or raise the limit")
            self.nodes[key] = (f"n{len(self.nodes)}", label, shape, style)
        elif self.nodes[key][1:] != (label, shape, style):
            raise ValueError("conflicting graph node identity")
        return key

    def edge(self, source, target, label, style="solid", direction="forward"):
        if len(self.edges) >= self.max_edges:
            raise ValueError("DOT edge limit exceeded; narrow the graph or raise the limit")
        if source not in self.nodes or target not in self.nodes:
            raise ValueError("missing graph endpoint")
        self.edges.append((source, target, label, style, direction))

    def render(self):
        lines = ["digraph discovery {", "  graph [rankdir=LR, labelloc=t, label=" +
                 quote(self.title + "\nSolid: linked/structural observation; dashed: provisional; "
                       "dotted: unresolved or caller-supplied. Not verified runtime control flow.") + "];",
                 '  node [fontname="monospace"];', '  edge [fontsize=10];']
        for name, label, shape, style in self.nodes.values():
            lines.append(f"  {name} [label={quote(label)}, shape={shape}, style={style}];")
        for source, target, label, style, direction in self.edges:
            lines.append(f"  {self.nodes[source][0]} -> {self.nodes[target][0]} "
                         f"[label={quote(label)}, style={style}, dir={direction}];")
        return "\n".join(lines + ["}", ""])

    def address(self, role, pc, shape="box"):
        return self.node((role, uint32(pc)), f"{role}\n{hx(pc)}", shape)


def flow(dot, report):
    vu = report["kind"] == "vu_flow_candidates"
    if vu and report["unit"] not in ("vu0", "vu1"):
        raise ValueError("invalid VU unit")
    nodes = {}
    for row in report["nodes"]:
        pc = uint32(row["pc"])
        if pc in nodes:
            raise ValueError("duplicate ordinary flow PC")
        nodes[pc] = row
        words = row["words"] if vu else row["word"]
        raw = ("unknown" if words is None else
               f"{hx(words['upper'])} : {hx(words['lower'])}" if vu else hx(words))
        label = f"{hx(pc)}\n{raw}\n{row['boundary']}"
        if pc == report["entry"]:
            label += "\nentry"
        if row["delay_pc"] is not None:
            delay = row["delay_words"] if vu else row["delay_word"]
            delay_raw = ("unknown" if delay is None else
                         f"{hx(delay['upper'])} : {hx(delay['lower'])}" if vu else hx(delay))
            label += f"\ndelay {hx(row['delay_pc'])}: {delay_raw}"
        dot.node(("pc", pc), label)
    if uint32(report["entry"]) not in nodes:
        raise ValueError("missing flow entry")
    for pc, row in nodes.items():
        for edge in row["successors"]:
            target = uint32(edge if vu else edge["target"])
            key = ("pc", target) if target in nodes else dot.address("outside walk", target)
            if vu:
                label = ("direct target" if target == row["direct_target"] else
                         "fallthrough" if target == row["conditional_fallthrough"] else "successor")
                if row["delay_pc"] is not None:
                    label += "; associated delay " + hx(row["delay_pc"])
                style = "solid"
            else:
                label = edge["kind"] + ("; executes delay" if edge["executes_delay"] else "; no delay")
                style = "dashed" if (edge["kind"] == "call_return_candidate" or
                                     edge.get("traversed") is False) else "solid"
                if edge.get("traversed") is False:
                    label += "; not traversed"
            dot.edge(("pc", pc), key, label, style)
        if not vu and row["indirect_low_word_candidate"] is not None:
            target = dot.address("linked candidate", row["indirect_low_word_candidate"])
            dot.edge(("pc", pc), target, "indirect low word; not traversed", "dashed")
        elif row["boundary"] in ("indirect", "unresolved_indirect"):
            target = dot.node(("unresolved", pc), "unresolved indirect", "ellipse", "dotted")
            dot.edge(("pc", pc), target, "unknown destination", "dotted")


def relationships(dot, report, focus):
    walks = {uint32(row["entry"]): row for row in report["walks"]}
    if len(walks) != len(report["walks"]):
        raise ValueError("duplicate entry walk")
    selected = set(walks) if focus is None else {focus}
    if focus is not None and focus not in walks:
        raise ValueError("focus is not an entry walk")
    edges = []
    for row in report["relations"]:
        source, target = uint32(row["from"]), uint32(row["to"])
        if source not in walks or target not in walks:
            raise ValueError("invalid relationship reference")
        if focus is None or focus in (source, target):
            selected.update((source, target))
            edges.append(row)
    for pc in sorted(selected):
        row = walks[pc]
        label = (f"entry {hx(pc)}\nordinary {row['ordinary']}; delay {row['delays']}"
                 f"\nshared ordinary {row['shared_ordinary']}; shared delay {row['shared_delays']}")
        if row["node_limited"]:
            label += "\nnode limited"
        dot.node(("entry", pc), label)
    for row in edges:
        dot.edge(("entry", row["from"]), ("entry", row["to"]), row["kind"], "dashed")
    for pc in sorted(selected):
        row = walks[pc]
        if "thunk_transfer" not in row:
            continue
        source = ("entry", pc)
        jump = dot.address("thunk transfer", row["thunk_transfer"])
        dot.edge(source, jump, "provisional thunk", "dashed")
        if "thunk_slot" in row:
            slot = dot.address("linked slot", row["thunk_slot"], "ellipse")
            dot.edge(jump, slot, "load slot; linked raw " + hx(row["thunk_linked_raw"]), "dashed")
            if "thunk_linked_target" in row:
                dot.edge(slot, dot.address("linked candidate", row["thunk_linked_target"]),
                         "linked value; not runtime", "dashed")
        if "thunk_target" in row:
            dot.edge(jump, dot.address("thunk candidate", row["thunk_target"]), "candidate", "dashed")
        elif row["thunk_indirect"]:
            unknown = dot.node(("unknown", pc), "unresolved runtime target", "ellipse", "dotted")
            dot.edge(jump, unknown, "unknown", "dotted")


def object_dispatch(dot, report, focus):
    for site in report["sites"]:
        pc = uint32(site["jump_pc"])
        if focus is not None and focus != pc and all(step["pc"] != focus for step in site["dependencies"]):
            continue
        root = dot.node(("root", pc), f"r{site['root_register']}\nunresolved root", "ellipse", "dotted")
        previous = root
        for index, step in enumerate(site["dependencies"]):
            label = (f"{hx(step['pc'])}\n{hx(step['word'])}\n{step['kind']} "
                     f"r{step['result_register']}, r{step['base_register']} {offset(step['offset'])}")
            key = dot.node(("step", pc, index), label)
            dot.edge(previous, key, "lexical dependency", "dashed")
            previous = key
        jump = dot.node(("jump", pc), f"{hx(pc)}\n{'JALR' if site['link'] else 'JR'} r{site['source_register']}")
        dot.edge(previous, jump, "sampled register", "dashed")
        unknown = dot.node(("unknown", pc), "unresolved runtime target", "ellipse", "dotted")
        dot.edge(jump, unknown, "unknown", "dotted")


def table_families(dot, report, focus, slot_offset, receiver_offset, different_only):
    layouts = report["layouts"]
    selected = set()
    relations = []
    bases = set()
    for row in layouts:
        base = uint32(row["base"])
        if base in bases:
            raise ValueError("duplicate table base")
        bases.add(base)
    if focus is not None and focus not in bases:
        raise ValueError("focus is not a table base")
    for relation in report["relations"]:
        a, b = relation["first"], relation["second"]
        if type(a) is not int or type(b) is not int or not 0 <= a < b < len(layouts):
            raise ValueError("invalid family relationship")
        if focus is not None and focus not in (layouts[a]["base"], layouts[b]["base"]):
            continue
        if receiver_offset is not None and any(receiver_offset not in layouts[i]["receiver_offsets"]
                                               for i in (a, b)):
            continue
        differing = relation["different_offsets"]
        shared = relation["shared_offsets"]
        if different_only and not differing:
            continue
        if slot_offset is not None and slot_offset not in (differing if different_only else differing + shared):
            continue
        selected.update((a, b))
        relations.append(relation)
    if slot_offset is None and not different_only:
        selected.update(i for i, row in enumerate(layouts)
                        if (focus is None or row["base"] == focus) and
                        (receiver_offset is None or receiver_offset in row["receiver_offsets"]))
    for i in sorted(selected):
        row = layouts[i]
        label = (f"table {hx(row['base'])}\nrun {hx(row['run_address'])}"
                 f"\n{len(row['methods'])} observed slots; {len(row['store_indices'])} stores")
        if receiver_offset is not None:
            label += "\nreceiver " + offset(receiver_offset)
        if slot_offset is not None:
            targets = [hx(method["linked_target"]) for method in row["methods"] if method["offset"] == slot_offset]
            label += f"\n{offset(slot_offset)}: " + (", ".join(targets) or "unobserved")
        dot.node(("table", i), label)
    for relation in relations:
        label = f"{relation['shared']} shared; {relation['different']} different"
        if slot_offset is not None:
            label += f"\n{offset(slot_offset)} " + ("different" if slot_offset in relation["different_offsets"] else "shared")
        dot.edge(("table", relation["first"]), ("table", relation["second"]), label, "dashed", "none")


def table_slots(dot, report, focus):
    stores, shapes = report["stores"], report["shapes"]
    selected_stores, selected_shapes = set(), set()
    for i, shape in enumerate(shapes):
        if focus is None or focus in shape["jump_pcs"]:
            selected_shapes.add(i)
            dot.node(("shape", i), f"dispatch shape\nreceiver {offset(shape['receiver_offset'])}"
                     f"; table {offset(shape['table_offset'])}\n{len(shape['jump_pcs'])} sites", "ellipse")
    for slot in report["slots"]:
        a, b = slot["store_index"], slot["shape_index"]
        if type(a) is not int or type(b) is not int or not 0 <= a < len(stores) or not 0 <= b < len(shapes):
            raise ValueError("invalid table slot reference")
        if b not in selected_shapes:
            continue
        selected_stores.add(a)
        store = stores[a]
        table = dot.address("installed table base", store["table_address"], "ellipse")
        node = dot.node(("table-slot", uint32(store["table_address"]), uint32(slot["slot_address"])),
                        f"linked slot {hx(slot['slot_address'])}\nbase {hx(store['table_address'])}")
        target = dot.address("linked candidate", slot["linked_target"])
        dot.edge(("shape", b), node, "offset compatible; not an edge", "dashed")
        dot.edge(table, node, "observed slot", "solid")
        dot.edge(node, target, "linked value; runtime unknown", "dashed")
    if focus is None:
        selected_stores.update(range(len(stores)))
    for a in sorted(selected_stores):
        store = stores[a]
        node = dot.node(("store", a), f"store {hx(store['store_pc'])}\nr{store['receiver_register']}"
                        f" {offset(store['receiver_offset'])}")
        table = dot.address("installed table base", store["table_address"], "ellipse")
        dot.edge(node, table, "lexical installation", "dashed")


def assignments(dot, report, focus):
    for slot in report["slots"]:
        address = uint32(slot["address"])
        if focus is not None and focus != address and focus not in slot["jump_pcs"]:
            continue
        key = dot.node(("slot", address), f"writable slot {hx(address)}\nlinked: {hx(slot['linked_raw'])}"
                       f"\nruntime unknown; {slot['unknown_values']} unknown stores"
                       f"\nconflicting constants: {slot['conflicting_values']}", "ellipse")
        for store in slot["stores"]:
            node = dot.address("store", store["pc"])
            value = store["value"]
            label = "unknown value" if value is None else "constant " + hx(value["value"])
            dot.edge(node, key, label, "dotted" if value is None else "dashed")
            if store["executable_candidate"]:
                dot.edge(node, dot.address("linked candidate", value["value"]), "mapped code value", "dashed")
        for pc in slot["jump_pcs"]:
            dot.edge(key, dot.address("indirect consumer", pc), "lexical load; runtime unknown", "dashed")


def indirect(dot, report, focus):
    for site in report["loads"] + report["switches"]:
        pc = uint32(site["jump_pc"])
        if focus is not None and focus not in (pc, site["start"]):
            continue
        jump = dot.address("indirect transfer", pc)
        for slot in ([site["slot"]] if "slot" in site else site["slots"]):
            key = dot.address("linked slot", slot["slot_address"], "ellipse")
            dot.edge(jump, key, "linked load" if "slot" in site else "guarded table", "dashed")
            if "target" in slot:
                target = dot.address("linked candidate", slot["target"])
                dot.edge(key, target, slot["status"], "dashed")
            else:
                unknown = dot.node(("unknown", slot["slot_address"]), "unresolved linked target", "ellipse", "dotted")
                dot.edge(key, unknown, slot["status"], "dotted")
        if "fallback" in site:
            dot.edge(jump, dot.address("guard fallback", site["fallback"]), "guard fallback", "dashed")


def runtime(dot, report, focus):
    for index, event in enumerate(report["transfers"]):
        pc = uint32(event["source_pc"])
        if focus is not None and focus != pc:
            continue
        source = dot.address("transfer source", pc)
        node = dot.node(("event", index), f"event {event['index']}\nword {hx(event['source_word'])}"
                        f"\nr{event['source_register']}; linked word match: {event['source_word_matches_elf']}",
                        "box", "dotted")
        dot.edge(source, node, "caller-supplied observation", "dotted")
        correlation = event.get("static_correlation")
        if correlation is not None:
            lines = [f"static correlation: {correlation['status']}"]
            for kind in ("object_dispatch", "pointer_slot"):
                item = correlation[kind]
                if item is None:
                    continue
                lines.append(kind)
                for field in ("first_address_matches", "second_address_matches", "read_address_matches",
                              "loaded_target_matches", "observed_target_matches_assignment"):
                    if field in item:
                        lines.append(f"{field}: {item[field]}")
                for field in ("table_base", "expected_slot_address", "address"):
                    if field in item:
                        lines.append(f"{field}: {hx(item[field])}")
                linked = item.get("compatible_linked_slot")
                if linked is not None:
                    lines.append("linked candidate: " + hx(linked["linked_target"]))
                    lines.append("linked target matches: " + str(linked["linked_target_matches_observed"]))
            key = dot.node(("correlation", index), "\n".join(lines))
            dot.edge(node, key, "static comparison; not runtime proof", "dashed")
        for i, read in enumerate(event.get("memory_reads", [])):
            key = dot.node(("read", index, i), f"load {hx(read['load_pc'])}\naddress {hx(read['address'])}"
                           f"\nvalue {hx(read['value'])}", "ellipse", "dotted")
            dot.edge(node, key, "reported read", "dotted")
        if "receiver" in event:
            receiver = event["receiver"]
            key = dot.node(("receiver", index), f"r{receiver['register']}\n{hx(receiver['value'])}", "ellipse", "dotted")
            dot.edge(node, key, "reported receiver", "dotted")
        target = event["target"]
        key = (dot.node(("unknown", index), "unknown target", "ellipse", "dotted") if target is None
               else dot.address("reported target", target))
        dot.edge(node, key, "reported target; not authenticated", "dotted")


HANDLERS = {
    "ee_flow_candidates": flow,
    "ee_intraprocedural_candidates": flow,
    "vu_flow_candidates": flow,
    "ee_entry_relationships": relationships,
    "ee_object_dispatch": object_dispatch,
    "ee_vtable_evidence": table_slots,
    "ee_vtable_families": table_families,
    "ee_pointer_assignments": assignments,
    "ee_indirect_evidence": indirect,
    "ee_transfer_evidence": runtime,
}


def select_report(report, source_index):
    if not isinstance(report, dict) or type(report.get("interchange_version")) is not int or report["interchange_version"] != 1:
        raise ValueError("expected version-1 report")
    if report["kind"] == "discovery_evidence":
        sources = report["sources"]
        if source_index is not None:
            if not 0 <= source_index < len(sources):
                raise ValueError("invalid source index")
            sources = [sources[source_index]]
        choices = [row for source in sources for row in source["records"] if row["kind"] in HANDLERS]
        if len(choices) != 1:
            raise ValueError("select a bundle source containing exactly one supported report")
        return select_report(choices[0], None)
    if source_index is not None:
        raise ValueError("--source-index requires a discovery evidence bundle")
    if report["kind"] not in HANDLERS:
        raise ValueError("unsupported DOT report kind")
    return report


def render_dot(report, *, focus=None, slot_offset=None, receiver_offset=None, different_only=False,
               source_index=None, max_nodes=MAX_NODES, max_edges=MAX_EDGES):
    report = select_report(report, source_index)
    kind = report["kind"]
    if focus is not None:
        uint32(focus)
    if slot_offset is not None:
        uint32(slot_offset)
    if not 1 <= max_nodes <= MAX_NODES or not 1 <= max_edges <= MAX_EDGES:
        raise ValueError("invalid graph limits")
    if receiver_offset is not None:
        if type(receiver_offset) is not int or not -32768 <= receiver_offset <= 32767:
            raise ValueError("invalid signed receiver offset")
    if (slot_offset is not None or receiver_offset is not None or different_only) and kind != "ee_vtable_families":
        raise ValueError("table filters require ee_vtable_families")
    title = kind + (f" | focus {hx(focus)}" if focus is not None else "")
    if slot_offset is not None:
        title += " | slot " + offset(slot_offset)
    if receiver_offset is not None:
        title += " | receiver " + offset(receiver_offset)
    if different_only:
        title += " | differing slots only"
    if kind == "vu_flow_candidates":
        title += " | " + report["unit"]
    dot = Dot(title, max_nodes, max_edges)
    handler = HANDLERS[kind]
    if handler is flow:
        if focus is not None:
            raise ValueError("select the entry in the native flow command, not --focus")
        handler(dot, report)
    elif handler is table_families:
        handler(dot, report, focus, slot_offset, receiver_offset, different_only)
    else:
        handler(dot, report, focus)
    return dot.render()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, help="JSON report; default stdin")
    parser.add_argument("--output", type=Path, help="DOT file; default stdout")
    parser.add_argument("--focus", type=lambda value: uint32(int(value, 0)))
    parser.add_argument("--slot-offset", type=lambda value: uint32(int(value, 0)))
    parser.add_argument("--receiver-offset", type=lambda value: int(value, 0))
    parser.add_argument("--different-only", action="store_true")
    parser.add_argument("--source-index", type=int)
    parser.add_argument("--max-nodes", type=int, default=MAX_NODES)
    parser.add_argument("--max-edges", type=int, default=MAX_EDGES)
    args = parser.parse_args()
    try:
        raw = read_bounded(args.input) if args.input else sys.stdin.buffer.read(MAX_INPUT + 1)
        if len(raw) > MAX_INPUT:
            raise ValueError("input exceeds 256 MiB")
        result = render_dot(json.loads(raw), focus=args.focus, slot_offset=args.slot_offset,
                            receiver_offset=args.receiver_offset, different_only=args.different_only,
                            source_index=args.source_index,
                            max_nodes=args.max_nodes, max_edges=args.max_edges)
        if args.output:
            args.output.write_text(result, encoding="utf-8", newline="\n")
        else:
            sys.stdout.write(result)
    except (OSError, ValueError, KeyError, TypeError, IndexError, AttributeError, RecursionError) as error:
        parser.exit(1, f"error: {error}\n")


if __name__ == "__main__":
    main()
