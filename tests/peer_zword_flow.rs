// Test-only module appended to the pinned peer's flow source during optional CI.
#[cfg(test)]
mod ee_reference_flow_probe {
    use super::{CodeSource, Limits, analyze_r5900};
    use std::collections::{BTreeMap, BTreeSet};
    use std::io::{BufRead, Write};

    struct Fixture(BTreeMap<u64, u32>);

    impl CodeSource for Fixture {
        fn is_executable_address(&self, address: u64) -> bool {
            self.0.contains_key(&address)
        }

        fn read_code(&self, address: u64, max_len: usize) -> anyhow::Result<Vec<u8>> {
            let mut result = Vec::new();
            for offset in (0..max_len.min(256)).step_by(4) {
                let Some(word) = self.0.get(&(address + offset as u64)) else { break };
                result.extend(word.to_le_bytes());
            }
            result.truncate(max_len);
            Ok(result)
        }
    }

    #[test]
    fn observations() -> anyhow::Result<()> {
        let input = std::fs::File::open(std::env::var("EE_REFERENCE_FLOW_CASES")?)?;
        assert!(input.metadata()?.len() <= 64 * 4096);
        let output = std::fs::File::create(std::env::var("EE_REFERENCE_PEER_FLOW")?)?;
        let mut output = std::io::BufWriter::new(output);
        let mut names = BTreeSet::new();
        for line in std::io::BufReader::new(input).lines() {
            let line = line?;
            let mut fields = line.split_whitespace();
            let name = fields.next().expect("case name");
            assert!(name.bytes().all(|b| b.is_ascii_lowercase() || b.is_ascii_digit() || b == b'_'));
            assert!(names.insert(name.to_owned()) && names.len() <= 64);
            let entry = u64::from_str_radix(fields.next().expect("entry"), 16)?;
            assert!(entry <= 0xfffffe00 && entry % 4 == 0);
            let mut words = BTreeMap::new();
            for (index, token) in fields.enumerate() {
                assert!(index < 64);
                if token != "-" {
                    assert_eq!(token.len(), 8);
                    words.insert(entry + 4 * index as u64, u32::from_str_radix(token, 16)?);
                }
            }
            assert!(words.contains_key(&entry));
            let graph = analyze_r5900(&Fixture(words), entry, Limits { max_instructions: 64, max_blocks: 64 })?;
            serde_json::to_writer(&mut output, &serde_json::json!({"case": name, "graph": graph}))?;
            writeln!(output)?;
        }
        assert!(!names.is_empty());
        output.flush()?;
        Ok(())
    }
}
