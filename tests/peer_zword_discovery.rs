// Original test-only adapter. Execute the pinned public discovery API.
#[cfg(test)]
mod ee_reference_discovery_probe {
    use super::{discover, DiscoveryLimits};
    use crate::image::Image;
    use std::{env, fs, path::PathBuf};

    #[test]
    fn observations() {
        let root = PathBuf::from(env::var_os("EE_REFERENCE_DISCOVERY_CASES").unwrap());
        let mut folders: Vec<_> = fs::read_dir(&root)
            .unwrap()
            .map(|entry| entry.unwrap().path())
            .filter(|path| path.is_dir())
            .collect();
        folders.sort();
        assert!(matches!(folders.len(), 8 | 16));
        for folder in folders {
            let image = match Image::open(&folder.join("image.elf")) {
                Ok(image) => image,
                Err(error) => {
                    let output = fs::File::create(folder.join("peer.json")).unwrap();
                    serde_json::to_writer_pretty(output, &serde_json::json!({"open_error": format!("{error:#}")})).unwrap();
                    continue;
                }
            };
            let result = discover(&image, DiscoveryLimits {
                max_candidates: 256,
                max_instructions: 4096,
                max_scan_bytes: 4096,
            });
            let output = fs::File::create(folder.join("peer.json")).unwrap();
            serde_json::to_writer_pretty(output, &result).unwrap();
        }
    }
}
