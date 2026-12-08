"""Compare bounded original flow fixtures without identifying unlike graph shapes."""
import argparse
import hashlib
import json
import pathlib


def load(path, key, cap):
    if path.stat().st_size > 4 * 1024 * 1024:
        raise ValueError("input too large")
    result = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        row = json.loads(line)
        index = key(row)
        if index in result or len(result) >= cap:
            raise ValueError("duplicate or excess observation")
        result[index] = row
    return result


def compare(native, peer):
    if set(native) != {(case, policy) for case in peer for policy in (0, 1)}:
        raise ValueError("different case sets")
    results = []
    for case in sorted(peer):
        graph = peer[case]["graph"]
        rows = {row["address"]: row for block in graph["blocks"] for row in block["instructions"]}
        entry = graph["entry"]
        root = rows[entry]
        slot = rows.get(entry + 4)
        peer_edges = set(root["successors"])
        # Only collapse a slot explicitly labelled as ending a pending transfer.
        # A separate ordinary entry at that address is not equivalent.
        slot_context = slot is not None and slot["flow"] == "mips_delay_end" and entry + 4 in peer_edges
        if slot_context:
            peer_edges.remove(entry + 4)
            peer_edges.update(slot["successors"])
        for policy in (0, 1):
            local = native[case, policy]
            if local["entry"] != entry:
                raise ValueError("entry mismatch")
            nodes = {node["pc"]: node for node in local["nodes"]}
            node = nodes[entry]
            local_edges = {edge[0] for edge in node["edges"] if not (policy == 1 and edge[1] == 3)}
            results.append({"case": case, "policy": policy, "native_entry_edges": node["edges"],
                            "native_boundary": node["boundary"], "peer_entry_flow": root["flow"],
                            "peer_entry_edges": root["successors"],
                            "peer_slot_edges": slot["successors"] if slot_context else None,
                            "peer_calls": graph["call_targets"], "peer_status": graph["status"],
                            "native_only_projected_entry_targets": sorted(local_edges - peer_edges),
                            "peer_only_projected_entry_targets": sorted(peer_edges - local_edges),
                            "native_reached": sorted(pc for pc, n in nodes.items() if n["word"] is not None),
                            "peer_recorded": sorted(rows), "peer_warnings": graph["warnings"]})
    return results


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("native", "peer", "report"):
        parser.add_argument("--" + name, type=pathlib.Path, required=True)
    args = parser.parse_args()
    native = load(args.native, lambda row: (row["case"], row["policy"]), 128)
    peer = load(args.peer, lambda row: row["case"], 64)
    rows = compare(native, peer)
    if not rows:
        raise ValueError("empty comparison")
    report = {"schema": "zword-flow-observations-v1", "peer_revision": "13399e63690f8a15fdede1657a841b2aa420dcf6",
              "input_sha256": {name: hashlib.sha256(getattr(args, name).read_bytes()).hexdigest() for name in ("native", "peer")},
              "cases": len(peer), "rows": rows}
    args.report.write_text(json.dumps(report, sort_keys=True, indent=2) + "\n", encoding="utf-8")
    print(f"{len(peer)} cases, {len(rows)} policy projections; raw graph streams retained")


if __name__ == "__main__":
    main()
