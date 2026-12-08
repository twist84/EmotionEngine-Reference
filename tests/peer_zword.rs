// Test-only observer installed in the pinned peer's crate during optional CI.
// No decoder implementation is copied or changed.
#[test]
fn ee_reference_decoder_observations() -> Result<(), Box<dyn std::error::Error>> {
    use std::io::{BufRead, Write};

    let input = std::fs::File::open(std::env::var("EE_REFERENCE_WORDS")?)?;
    assert!(input.metadata()?.len() <= 65536 * 9);
    let output = std::fs::File::create(std::env::var("EE_REFERENCE_PEER_JSONL")?)?;
    let mut output = std::io::BufWriter::new(output);
    let mut previous = None;
    let mut count = 0usize;
    for line in std::io::BufReader::new(input).lines() {
        let line = line?;
        assert_eq!(line.len(), 8);
        let word = u32::from_str_radix(&line, 16)?;
        assert!(previous.is_none_or(|prior| prior < word));
        previous = Some(word);
        count += 1;
        assert!(count <= 65536);
        let observed = crate::r5900::decode(0x0010_0000, &word.to_le_bytes()).map(|decoded| {
            serde_json::json!({
                "text": decoded.text,
                "flow": format!("{:?}", decoded.flow),
                "target": decoded.target,
                "control": format!("{:?}", decoded.control),
                "reads": decoded.reads,
                "writes": decoded.writes,
                "delayed_write": decoded.delayed_write,
                "operation": format!("{:?}", decoded.operation),
            })
        });
        serde_json::to_writer(&mut output, &serde_json::json!({
            "word": word,
            "observed": observed,
        }))?;
        writeln!(output)?;
    }
    assert!(count > 0);
    output.flush()?;
    Ok(())
}
