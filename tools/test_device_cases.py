"""Synthetic device metadata examples, not hardware or runtime validation."""
from validate_reference import read


def unpack_words(selector, num, cl, wl):
    entry = read("hardware/vif-unpack.json")["records"][selector]
    if not entry["defined_in_peer"]:
        raise ValueError("undefined in peer table")
    num = num or 256
    wl = wl or 256
    consumed = num if wl <= cl else (num // wl) * cl + min(num % wl, cl)
    return (consumed * entry["source_bytes"] + 3) // 4


def gif_qwords(flg, nloop, nreg):
    rule = read("hardware/gif-packets.json")["records"][flg]["payload"]
    count = nloop * (nreg or 16)
    if rule == "nloop_times_nreg_qwords":
        return count
    if rule == "ceil_nloop_times_nreg_div_2_qwords":
        return (count + 1) // 2
    return nloop


def tag_addresses(tag_id, tadr, qwc, external, stack):
    tag = read("hardware/dma-chain.json")["records"][tag_id]
    inline = tadr + 16
    after = inline + qwc * 16
    data = external if tag["payload"] == "external" else inline
    next_tag = {"sequential_tag": inline, "after_payload": after,
                "external": external}.get(tag["next_tag"])
    terminal = tag["terminal"]
    if tag.get("extra") == "push_after_payload":
        if len(stack) >= 2:
            raise ValueError("stack overflow")
        stack.append(after)
    if tag.get("extra") == "pop_or_end":
        if stack:
            next_tag = stack.pop()
        else:
            terminal = True
    return data, next_tag, terminal


def check():
    for selector, num, cl, wl, expected in (
        (12, 0, 1, 1, 1024),
        (13, 3, 1, 1, 6),
        (14, 3, 1, 2, 2),
        (15, 3, 1, 1, 2),
        (0, 3, 4, 2, 3),
        (1, 5, 2, 4, 2),
        (2, 1, 1, 0, 1),
        (8, 1, 1, 1, 3),
    ):
        assert unpack_words(selector, num, cl, wl) == expected
    for flg, nloop, nreg, expected in (
        (0, 2, 0, 32), (1, 3, 1, 2), (2, 7, 0, 7),
        (3, 7, 2, 7), (0, 0, 0, 0),
    ):
        assert gif_qwords(flg, nloop, nreg) == expected
    stack = []
    assert tag_addresses(1, 0x100, 2, 0, stack) == (0x110, 0x130, False)
    assert tag_addresses(3, 0x100, 2, 0x800, stack) == (0x800, 0x110, False)
    assert tag_addresses(5, 0x100, 2, 0x800, stack) == (0x110, 0x800, False)
    assert tag_addresses(6, 0x800, 1, 0, stack) == (0x810, 0x130, False)
    assert tag_addresses(6, 0x900, 0, 0, stack) == (0x910, None, True)
    rules = {x["name"]: x for x in read("hardware/mmio-access-observations.json")["records"]}
    assert rules["intc_stat"]["write_policy"] == "write_one_clear"
    assert rules["intc_mask"]["write_policy"] == "write_one_toggle"
    value, word = 0x00030007, 0x00050002
    clear, toggle = [int(x["mask"], 16) for x in rules["d_stat"]["fields"]]
    assert (value & ~(word & clear)) ^ (word & toggle) == 0x00060005
    print("Synthetic device cases: OK (21 cases)")


if __name__ == "__main__":
    check()
