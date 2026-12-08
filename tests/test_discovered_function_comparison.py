"""Check the linked candidate matcher using original synthetic ELF images."""
import json
import struct
import subprocess
import sys
import tempfile
from pathlib import Path


def image(base, immediate=1, delay=0):
    data = bytearray(512)
    data[:7] = b"\x7fELF\x01\x01\x01"
    words = (0x27bdfff0, 0xafbf000c, 0x0c000000 | ((base + 32) >> 2), delay,
             0x8fbf000c, 0x27bd0010, 0x03e00008, 0,
             0x24820000 | immediate, 0x24420001, 0x03e00008, 0)
    size = len(words) * 4
    struct.pack_into("<HHIIIIIHHHHHH", data, 16, 2, 8, 1, base, 52, 84,
                     0x00920000, 52, 32, 1, 40, 3, 1)
    struct.pack_into("<8I", data, 52, 1, 336, base, 0, size, size, 5, 4)
    names = b"\0.shstrtab\0.text\0"
    data[288:288 + len(names)] = names
    struct.pack_into("<10I", data, 124, 1, 3, 0, 0, 288, len(names), 0, 0, 1, 0)
    struct.pack_into("<10I", data, 164, 11, 1, 6, base, 336, size, 0, 0, 4, 0)
    struct.pack_into("<12I", data, 336, *words)
    return data


def duplicate_image(base, swap=False):
    data = image(base)
    # Two unique callers, two identical leaf bodies. Swap the linked targets
    # in the second image, so address order cannot resolve the duplicates.
    targets = (base + 80, base + 64) if swap else (base + 64, base + 80)
    words = []
    for i, target in enumerate(targets):
        words.extend((0x27bdfff0, 0xafbf000c, 0x0c000000 | (target >> 2),
                      0x24840001 + i, 0x8fbf000c, 0x27bd0010, 0x03e00008, 0))
    words.extend((0x24820001, 0x24420001, 0x03e00008, 0) * 2)
    size = len(words) * 4
    struct.pack_into("<II", data, 68, size, size)
    struct.pack_into("<I", data, 184, size)
    struct.pack_into("<24I", data, 336, *words)
    return data


def address_image(base, text, mapped=True, ori=False):
    data = image(base)
    target = base + 48 if mapped else base + 0x4000
    high = (target if ori else target + 0x8000) >> 16
    words = (0x3c040000 | high, (0x34840000 if ori else 0x24840000) | (target & 0xffff),
             0x03e00008, 0)
    struct.pack_into("<II", data, 68, 176, 176)
    struct.pack_into("<I", data, 184, 16)
    struct.pack_into("<4I", data, 336, *words)
    data[352:] = bytes(len(data) - 352)
    data[384:384 + len(text)] = text
    return data


def similar_image(base, change=0, unrelated=False):
    data = image(base)
    words = [0x27bdfff0, 0xafbf000c, 0x0c000000 | ((base + 32) >> 2), 0,
             0x8fbf000c, 0x27bd0010, 0x03e00008, 0]
    words.extend((0x34840000 if unrelated else 0x24420000) | (i + 1 + (change if i == 3 else 0))
                 for i in range(10))
    words.extend((0x03e00008, 0))
    size = len(words) * 4
    struct.pack_into("<II", data, 68, size, size)
    struct.pack_into("<I", data, 184, size)
    struct.pack_into(f"<{len(words)}I", data, 336, *words)
    return data


def long_image(base, count):
    data = image(base)
    words = [0x24420001] * count + [0x03e00008, 0]
    size = len(words) * 4
    data.extend(bytes(max(0, 336 + size - len(data))))
    struct.pack_into("<II", data, 68, size, size)
    struct.pack_into("<I", data, 184, size)
    struct.pack_into(f"<{len(words)}I", data, 336, *words)
    return data


def chained_image(base, swap=False, collapse=False):
    data = image(base)
    words = []
    for i in range(2):
        target = 0 if collapse else (1 - i if swap else i)
        words.extend((0x27bdfff0, 0xafbf000c, 0x0c000000 | ((base + 64 + 32 * target) >> 2),
                      0x24840001 + i, 0x8fbf000c, 0x27bd0010, 0x03e00008, 0))
    for i in range(2):
        words.extend((0x27bdfff0, 0xafbf000c, 0x0c000000 | ((base + 128 + 16 * i) >> 2),
                      0x24840003, 0x8fbf000c, 0x27bd0010, 0x03e00008, 0))
    words.extend((0x24820001, 0x24420001, 0x03e00008, 0) * 2)
    size = len(words) * 4
    struct.pack_into("<II", data, 68, size, size)
    struct.pack_into("<I", data, 184, size)
    struct.pack_into(f"<{len(words)}I", data, 336, *words)
    return data


def neighbourhood_image(base, values):
    data = image(base)
    words = []
    for value in values:
        words.extend((0x27bdfff0, 0xafbf000c, 0x24820000 | value, 0x8fbf000c,
                      0x27bd0010, 0x03e00008, 0, 0))
    size = len(words) * 4
    data.extend(bytes(max(0, 336 + size - len(data))))
    struct.pack_into("<II", data, 68, size, size)
    struct.pack_into("<I", data, 184, size)
    struct.pack_into(f"<{len(words)}I", data, 336, *words)
    return data


def structural_image(base, change=0, duplicate=False, unrelated=False, extra_node=False):
    data = image(base)

    def anchor(value):
        return [0x27bdfff0, 0xafbf000c, 0x24820000 | value, 0x8fbf000c,
                0x27bd0010, 0x03e00008, 0, 0]

    body = [0x27bdfff0, 0xafbf000c]
    body.extend((0x34840000 if unrelated else 0x24420000) | (i + 1 + (change if i == 3 else 0))
                for i in range(10))
    if extra_node:
        body.append(0x24420001)
    body.extend((0x8fbf000c, 0x27bd0010, 0x03e00008, 0))
    words = anchor(101) + body + (body if duplicate else []) + anchor(102)
    size = len(words) * 4
    data.extend(bytes(max(0, 336 + size - len(data))))
    struct.pack_into("<II", data, 68, size, size)
    struct.pack_into("<I", data, 184, size)
    struct.pack_into(f"<{len(words)}I", data, 336, *words)
    return data


def outgoing_image(base, change, duplicate=False, unknown=False, unrelated=False):
    data = image(base)

    def anchor(value):
        return [0x27bdfff0, 0xafbf000c, 0x24820000 | value, 0x8fbf000c,
                0x27bd0010, 0x03e00008, 0, 0]

    def caller(target, value, unrelated=False):
        body = [0x27bdfff0, 0xafbf000c, 0x0c000000 | (target >> 2), 0]
        body.extend((0x34840000 if unrelated else 0x24420000) | (i + 1 + (value if i == 3 else 0))
                    for i in range(10))
        return body + [0x8fbf000c, 0x27bd0010, 0x03e00008, 0]

    right = base + 4 * (8 + 18 * 2)
    other = base if duplicate else (base + 0x4000 if unknown else right)
    words = anchor(101) + caller(base, change, unrelated) + caller(other, change + 100) + anchor(102)
    size = len(words) * 4
    data.extend(bytes(max(0, 336 + size - len(data))))
    struct.pack_into("<II", data, 68, size, size)
    struct.pack_into("<I", data, 184, size)
    struct.pack_into(f"<{len(words)}I", data, 336, *words)
    return data


def main():
    tool = str(Path(sys.argv[1]).resolve())
    with tempfile.TemporaryDirectory() as directory:
        paths = [Path(directory) / f"{i}.elf" for i in range(4)]
        for path, data in zip(paths, (image(0x1000), image(0x2000),
                                      image(0x3000, 2, 0x24840001), image(0x1000))):
            path.write_bytes(data)
        command = [tool, *map(str, paths)]
        raw = subprocess.check_output(command, timeout=30)
        assert raw == subprocess.check_output(command, timeout=30)
        report = json.loads(raw)
        assert report["kind"] == "ee_discovered_function_comparison"
        assert report["interchange_version"] == 1
        assert len(report["images"]) == 4
        groups = {}
        seen = set()
        for group in report["groups"]:
            members = {(m["image"], m["entry"]) for v in group["exact_variants"] for m in v}
            assert not seen & members
            seen |= members
            for member in members:
                groups[member] = group
        caller = groups[0, 0x1000]
        assert caller is groups[1, 0x2000] is groups[3, 0x1000]
        assert caller is not groups[2, 0x3000]
        assert len(caller["exact_variants"]) == 2
        assert {(m["image"], m["entry"]) for v in caller["exact_variants"] for m in v} == {
            (0, 0x1000), (1, 0x2000), (3, 0x1000)}
        leaf = groups[0, 0x1020]
        assert leaf is groups[1, 0x2020] is groups[3, 0x1020]
        assert leaf is not groups[2, 0x3020]
        assert len(leaf["exact_variants"]) == 1
        for info in report["images"]:
            assert info["eligible"] == sum(i == info["image"] for i, _ in seen)
            assert info["retained"] == info["eligible"] + len(info["node_limited"]) + len(info["incomplete"])
        context = json.loads(subprocess.check_output([tool, "--context", *map(str, paths)], timeout=30))
        assert context.pop("context")["anchor_groups"] == 0
        assert context == report
        paths[0].write_bytes(duplicate_image(0x1000))
        paths[1].write_bytes(duplicate_image(0x2000, True))
        context_cmd = [tool, "--context", str(paths[0]), str(paths[1])]
        context_raw = subprocess.check_output(context_cmd, timeout=30)
        assert context_raw == subprocess.check_output(context_cmd, timeout=30)
        context = json.loads(context_raw)["context"]
        resolved = [p for p in context["partitions"] if p["base_duplicate"] and p["unique"]]
        pairs = [{(m["image"], m["entry"]) for m in p["members"]} for p in resolved]
        assert {(0, 0x1040), (1, 0x2050)} in pairs
        assert {(0, 0x1050), (1, 0x2040)} in pairs
        # Signed ADDIU low half crosses 0x8000; ORI remains a distinct opcode.
        for ori in (False, True):
            variants = (address_image(0x1000, b"original text", ori=ori),
                        address_image(0x18000, b"original text", ori=ori),
                        address_image(0x3000, b"modified text", ori=ori),
                        address_image(0x4000, b"original text", mapped=False, ori=ori))
            for path, data in zip(paths, variants):
                path.write_bytes(data)
            ordinary = json.loads(subprocess.check_output(command, timeout=30))
            address_cmd = [tool, "--addresses", *map(str, paths)]
            address_raw = subprocess.check_output(address_cmd, timeout=30)
            assert address_raw == subprocess.check_output(address_cmd, timeout=30)
            result = json.loads(address_raw)
            groups = result.pop("addresses")["groups"]
            assert result == ordinary
            assert any(g["unique"] and g["pairs"] == 1 and
                       {(m["image"], m["entry"]) for m in g["members"]} ==
                       {(0, 0x1000), (1, 0x18000)} for g in groups)
        paths[0].write_bytes(similar_image(0x1000))
        paths[1].write_bytes(similar_image(0x2000, 20))
        similar_cmd = [tool, "--context", "--similar", str(paths[0]), str(paths[1])]
        similar_raw = subprocess.check_output(similar_cmd, timeout=30)
        assert similar_raw == subprocess.check_output(similar_cmd, timeout=30)
        result = json.loads(similar_raw)
        similar = result.pop("similarity")
        ordinary = json.loads(subprocess.check_output([tool, "--context", str(paths[0]), str(paths[1])], timeout=30))
        assert result == ordinary
        assert any(p["minimum_percent"] == 90 and
                   {(m["image"], m["entry"]) for m in p["members"]} ==
                   {(0, 0x1020), (1, 0x2020)} for p in similar["partitions"])
        paths[1].write_bytes(similar_image(0x2000, unrelated=True))
        negative = json.loads(subprocess.check_output(similar_cmd, timeout=30))
        assert not negative["similarity"]["partitions"]
        for count, limit in ((300, 512), (600, 1024)):
            paths[0].write_bytes(long_image(0x1000, count))
            paths[1].write_bytes(long_image(0x2000, count))
            pair = [str(paths[0]), str(paths[1])]
            default_raw = subprocess.check_output([tool, *pair], timeout=30)
            assert default_raw == subprocess.check_output([tool, "--max-nodes=256", *pair], timeout=30)
            default = json.loads(default_raw)
            assert all(base in info["node_limited"] for base, info in zip((0x1000, 0x2000), default["images"]))
            larger_raw = subprocess.check_output([tool, f"--max-nodes={limit}", *pair], timeout=30)
            larger = json.loads(larger_raw)
            assert larger["max_nodes"] == limit
            assert larger_raw == subprocess.check_output([tool, f"--max-nodes={limit}", *pair], timeout=30)
            assert any(group["words"] == count + 2 and
                       {(m["image"], m["entry"]) for variant in group["exact_variants"] for m in variant} ==
                       {(0, 0x1000), (1, 0x2000)} for group in larger["groups"])
        for flags in (("--max-nodes=0",), ("--max-nodes=2048",), ("--max-nodes=512", "--max-nodes=1024")):
            failed = subprocess.run([tool, *flags, *pair], capture_output=True, timeout=30)
            assert failed.returncode != 0 and not failed.stdout
        paths[0].write_bytes(chained_image(0x1000))
        paths[1].write_bytes(chained_image(0x2000, swap=True))
        pair = [str(paths[0]), str(paths[1])]
        iteration_cmd = [tool, "--iterate", *pair]
        iteration_raw = subprocess.check_output(iteration_cmd, timeout=30)
        assert iteration_raw == subprocess.check_output(iteration_cmd, timeout=30)
        result = json.loads(iteration_raw)
        iteration = result.pop("iteration")
        ordinary = json.loads(subprocess.check_output([tool, "--context", "--addresses", "--similar", *pair], timeout=30))
        assert result == ordinary and iteration["converged"]
        rounds = {r: [{(m["image"], m["entry"]) for m in match["members"]}
                      for match in iteration["matches"] if match["round"] == r] for r in (1, 2)}
        assert {(0, 0x1040), (1, 0x2060)} in rounds[1]
        assert {(0, 0x1060), (1, 0x2040)} in rounds[1]
        assert {(0, 0x1080), (1, 0x2090)} in rounds[2]
        assert {(0, 0x1090), (1, 0x2080)} in rounds[2]
        paths[1].write_bytes(chained_image(0x2000, collapse=True))
        negative = json.loads(subprocess.check_output(iteration_cmd, timeout=30))
        assert not negative["iteration"]["matches"]
        for i, values in enumerate(((1, 4, 2, 4, 3, 8), (1, 4, 2, 4, 3, 8), (1, 4, 2, 4, 3, 9))):
            paths[i].write_bytes(neighbourhood_image((i + 1) * 0x1000, values))
        triple = list(map(str, paths[:3]))
        neighbourhood_cmd = [tool, "--neighbourhood", *triple]
        neighbourhood_raw = subprocess.check_output(neighbourhood_cmd, timeout=30)
        assert neighbourhood_raw == subprocess.check_output(neighbourhood_cmd, timeout=30)
        result = json.loads(neighbourhood_raw)
        neighbourhood = result.pop("neighbourhood")
        assert result == json.loads(subprocess.check_output([tool, "--iterate", *triple], timeout=30))
        coordinates = lambda g: {(m["image"], m["entry"]) for m in g["members"]}
        assert [coordinates(g) for g in neighbourhood["complete"]] == [
            {(0, 0x1020), (1, 0x2020), (2, 0x3020)},
            {(0, 0x1060), (1, 0x2060), (2, 0x3060)}]
        assert [coordinates(g) for g in neighbourhood["partial"]] == [{(0, 0x10a0), (1, 0x20a0)}]
        paths[2].write_bytes(neighbourhood_image(0x3000, (1, 4, 4, 2, 4, 3, 9)))
        ambiguous = json.loads(subprocess.check_output(neighbourhood_cmd, timeout=30))["neighbourhood"]
        assert [coordinates(g) for g in ambiguous["complete"]] == [{(0, 0x1060), (1, 0x2060), (2, 0x3080)}]
        for i in range(3):
            paths[i].write_bytes(structural_image((i + 1) * 0x1000, i * 20))
        structural_cmd = [tool, "--structural", *triple]
        structural_raw = subprocess.check_output(structural_cmd, timeout=30)
        assert structural_raw == subprocess.check_output(structural_cmd, timeout=30)
        result = json.loads(structural_raw)
        structural = result.pop("structural")
        assert result == json.loads(subprocess.check_output(neighbourhood_cmd, timeout=30))
        assert structural["compared"] == 1 and structural["cells"] == 675
        assert len(structural["matches"]) == 1
        match = structural["matches"][0]
        assert coordinates(match) == {(0, 0x1020), (1, 0x2020), (2, 0x3020)}
        assert match["minimum_percent"] == 93
        assert all(m["before"] == 32 and m["after"] == 64 and m["words"] == 15 for m in match["members"])
        for variant in ({"duplicate": True}, {"unrelated": True}, {"extra_node": True}):
            paths[2].write_bytes(structural_image(0x3000, 40, **variant))
            rejected = json.loads(subprocess.check_output(structural_cmd, timeout=30))["structural"]
            assert not rejected["matches"]
        for i in range(3):
            paths[i].write_bytes(structural_image((i + 1) * 0x1000, i * 20))
        reverse = json.loads(subprocess.check_output([tool, "--structural", *reversed(triple)], timeout=30))
        assert [{(2 - m["image"], m["entry"]) for m in g["members"]}
                for g in reverse["structural"]["matches"]] == [coordinates(match)]
        failed = subprocess.run([tool, "--structural", "--structural", *triple], capture_output=True, timeout=30)
        assert failed.returncode != 0 and not failed.stdout
        # A graph-change match must be additional to every preceding section.
        paths[2].write_bytes(structural_image(0x3000, 40, extra_node=True))
        linear_cmd = [tool, "--linear", *triple]
        linear_raw = subprocess.check_output(linear_cmd, timeout=30)
        assert linear_raw == subprocess.check_output(linear_cmd, timeout=30)
        assert linear_raw == subprocess.check_output([tool, "--structural", "--linear", *triple], timeout=30)
        result = json.loads(linear_raw)
        linear = result.pop("linear")
        assert result == json.loads(subprocess.check_output(structural_cmd, timeout=30))
        assert not result["structural"]["matches"]
        assert linear["observations"] == 9 and linear["key_words"] == 57
        assert linear["partitions"] == 1 and linear["compared"] == 1 and linear["cells"] == 705
        assert len(linear["matches"]) == 1
        match = linear["matches"][0]
        assert coordinates(match) == {(0, 0x1020), (1, 0x2020), (2, 0x3020)}
        assert match["minimum_percent"] == 87
        assert match["maximum_chain_difference"] == match["maximum_total_difference"] == 1
        reverse = json.loads(subprocess.check_output([tool, "--linear", *reversed(triple)], timeout=30))
        assert [{(2 - m["image"], m["entry"]) for m in g["members"]}
                for g in reverse["linear"]["matches"]] == [coordinates(match)]
        for variant, refusal in (({"duplicate": True}, "ambiguous"), ({"unrelated": True}, "similarity_rejected")):
            paths[2].write_bytes(structural_image(0x3000, 40, extra_node=True, **variant))
            rejected = json.loads(subprocess.check_output(linear_cmd, timeout=30))["linear"]
            assert not rejected["matches"] and rejected[refusal] == 1
        paths[2].write_bytes(structural_image(0x3000, 40))
        reserved = json.loads(subprocess.check_output(linear_cmd, timeout=30))
        assert len(reserved["structural"]["matches"]) == 1
        assert not reserved["linear"]["matches"] and reserved["linear"]["filtered"] == 1
        failed = subprocess.run([tool, "--linear", "--linear", *triple], capture_output=True, timeout=30)
        assert failed.returncode != 0 and not failed.stdout
        # Full discovery-to-observation fixture with original fixed anchor callees.
        for i in range(3):
            paths[i].write_bytes(outgoing_image((i + 1) * 0x1000, i * 20))
        outgoing_cmd = [tool, "--outgoing-observations", *triple]
        outgoing_raw = subprocess.check_output(outgoing_cmd, timeout=30)
        assert outgoing_raw == subprocess.check_output(outgoing_cmd, timeout=30)
        assert outgoing_raw == subprocess.check_output([tool, "--linear", "--outgoing-observations", *triple], timeout=30)
        result = json.loads(outgoing_raw)
        outgoing = result.pop("outgoing_observations")
        assert result == json.loads(subprocess.check_output(linear_cmd, timeout=30))
        assert not result["structural"]["matches"] and not result["linear"]["matches"]
        assert outgoing["observations"] == 12 and outgoing["topology_words"] == 576
        assert outgoing["call_slots"] == outgoing["call_keys"] == 6 and outgoing["cells"] == 1536
        assert outgoing["resolved"] == 1 and outgoing["unique"] == outgoing["compared"] == 2
        expected = [{(i, (i + 1) * 0x1000 + offset) for i in range(3)} for offset in (32, 104)]
        assert [coordinates(c) for c in outgoing["candidates"]] == expected
        assert all(c["minimum_percent"] == 93 and c["distinct_anchors"] == len(c["calls"]) == 1
                   for c in outgoing["candidates"])
        reverse = json.loads(subprocess.check_output([tool, "--outgoing-observations", *reversed(triple)], timeout=30))
        assert [{(2 - m["image"], m["entry"]) for m in c["members"]}
                for c in reverse["outgoing_observations"]["candidates"]] == expected
        for variant in ({"duplicate": True}, {"unknown": True}, {"unrelated": True}):
            paths[2].write_bytes(outgoing_image(0x3000, 40, **variant))
            negative = json.loads(subprocess.check_output(outgoing_cmd, timeout=30))["outgoing_observations"]
            if variant.get("duplicate"):
                assert negative["unique"] == 0 and not negative["candidates"]
            elif variant.get("unknown"):
                assert negative["unresolved"] == 1 and not negative["candidates"]
                assert negative["call_keys"] == 6
            else:
                assert negative["rejected"] == 1 and [coordinates(c) for c in negative["candidates"]] == expected[1:]
        failed = subprocess.run([tool, "--outgoing-observations", "--outgoing-observations", *triple],
                                capture_output=True, timeout=30)
        assert failed.returncode != 0 and not failed.stdout
        paths[3].write_bytes(b"invalid ELF")
        failed = subprocess.run(command, capture_output=True, timeout=30)
        assert failed.returncode != 0 and not failed.stdout


if __name__ == "__main__":
    main()
