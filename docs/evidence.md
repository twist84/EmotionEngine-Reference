# Evidence policy

Every nontrivial architectural claim should identify its domain, encoding or register, source and revision, relevant hardware conditions and evidence class.

| Class | Meaning |
| --- | --- |
| Specified | Stated in an identified primary specification |
| Hardware-observed | Reproduced on physical hardware with recorded setup and raw results |
| Historical / reported | Prior console capture, published finding or expected result; identify whether raw output is available and do not claim a new reproduction |
| Synthetic | Independently constructed input or expected-result projection; tests the stated model, not physical hardware |
| Differential | Actual comparison with a named implementation/test oracle; not necessarily hardware proof |
| Source-inspected | Read from identified source code without running it |
| Hypothesis | Proposed explanation or investigation; not established |
| Disputed | Sources or tests disagree |

Record these classes separately. An expected-result fixture or self-control is not actual peer execution; missing data, crashes and incomplete runs are not matches. A source-inspected prediction is not an independently measured observation; a hardware observation need not establish all possible inputs. A decoder accepting an encoding is not proof that the operation is correctly executed. A successful game replay is not proof of ISA completeness.

## Suggested record fields

Stable ID; subsystem; instruction/register/format; claim; source URI and exact revision/page; evidence class; test inputs and expected outputs; relevant CPU mode, initial state and timing; limitations; conflicts; date; related implementation links.

For executable test cases, include only independently written synthetic inputs and redistributable data. Record generator version, seed, raw words, expected results, target hardware or implementation revision and test procedure. Do not upload game images, BIOS, proprietary SDK files or extracted proprietary program code.

When introducing machine-readable metadata, keep encodings, architectural operands and semantics separate from implementation-specific lowering and fallback. Explicitly represent unknown or unsupported cases. Require deterministic generation, schema validation, duplicate/overlap checks and regression tests before any consumer relies on generated output.
