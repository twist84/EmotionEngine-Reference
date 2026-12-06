# Optional read-only IDAPython bridge

This is an independently authored adapter for the versioned reference CLI,
not a replacement IDA processor, loader, hook or fork of an existing plugin.
It has no SDK build dependency and does not modify the database. Python
functions also work without IDA on immutable byte ranges.

## Example

Build ee-disasm locally, then load ee_reference_ida.py into the IDAPython
console (for example by adding this directory to sys.path):

```python
from ee_reference_ida import inspect_ida_range

records = inspect_ida_range(
    r"C:\Dev\EmotionEngine-Reference\build\Release\ee-disasm.exe",
    0x00100000, 0x00100040)
for record in records:
    print(hex(record["pc"]), record["text"], record["status"])
```

For VU microcode pass mode="vu0" or "vu1" and explicitly supply the
micro-memory byte PC, independent of the database address. The input is
a half-open range of initialized little-endian bytes. The caller must
choose the domain and ensure the selected bytes really are instructions.
The bridge reads database bytes, does not use debuggee memory, and
rejects uninitialized or non-octet addresses. It caps input at 4096
records and checks version, count, word identities, PCs and VU controls.
The CLI path is explicitly supplied and resolved locally. No shell is
used; temporary input is removed after inspection.

The IDAPython byte API was checked against the public
[ida_bytes reference](https://python.docs.hex-rays.com/ida_bytes/index.html).
The bridge uses nbits, is_loaded and get_db_byte. CI uses a synthetic
provider and the actual compiled CLI; live IDA compatibility has not
been tested. Run only on the IDA main thread with a static database.
Do not mistake recognized selectors for proven code or function entries.

## Integration boundaries

- An EE range can be compared with existing IDA MIPS disassembly, but
  selector disagreements should be logged with bytes and source revisions.
- A VU range requires an independently established micro-memory mapping.
  Static MPG candidates from VIF framing are not proof of execution.
- ELF Sony type and DVP names can be inspected independently with ee-elf.
  Do not attach an inferred overlay layout or create segments from names.
- A native processor extension or loader change would need a separately
  pinned SDK contract, live IDA testing and explicit ownership of database
  mutations. No third-party plugin source is included.
- See docs/discrepancies.md for source disagreements. Any upstream report
  should be a minimal reproducible finding, not a claim of hardware
  correctness. Do not submit externally without owner approval.
