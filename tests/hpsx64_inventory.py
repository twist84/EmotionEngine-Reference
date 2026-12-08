"""Hash source files in a pinned archive without extracting or running them."""
import hashlib
import json
import pathlib
import sys
import tarfile

PIN = "580553c0d28cf27c49f5bfbbce43a365d536009455fea244e3e0d2bedb56c8cd"


def inventory(path):
    if path.stat().st_size > 20_000_000:
        raise ValueError("compressed size limit")
    with path.open("rb") as stream:
        digest = hashlib.file_digest(stream, "sha256").hexdigest()
    if digest != PIN:
        raise ValueError("archive digest mismatch")
    records = []
    names = set()
    total = 0
    count = 0
    with tarfile.open(path, "r|xz") as archive:
        for member in archive:
            count += 1
            total += member.size
            if count > 30_000 or total > 268_435_456 or member.size < 0:
                raise ValueError("archive inventory limit")
            name = pathlib.PurePosixPath(member.name)
            if name.is_absolute() or ".." in name.parts or member.name in names:
                raise ValueError("invalid or duplicate member")
            names.add(member.name)
            if not member.isfile() or name.suffix.lower() not in {
                ".cpp", ".c", ".h", ".hpp", ".cc", ".cxx", ".inl"
            }:
                continue
            stream = archive.extractfile(member)
            if stream is None:
                raise ValueError("missing source bytes")
            with stream:
                source_digest = hashlib.file_digest(stream, "sha256").hexdigest()
            records.append({"path": member.name, "bytes": member.size,
                            "sha256": source_digest})
    if not records:
        raise ValueError("no source files")
    return {"schema_version": 1, "archive_sha256": digest,
            "archive_bytes": path.stat().st_size, "members": count,
            "declared_member_bytes": total,
            "source_files": sorted(records, key=lambda row: row["path"])}


if __name__ == "__main__":
    result = inventory(pathlib.Path(sys.argv[1]))
    pathlib.Path(sys.argv[2]).write_text(
        json.dumps(result, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print(f"Verified archive: {result['members']} members, "
          f"{len(result['source_files'])} source file identities")
