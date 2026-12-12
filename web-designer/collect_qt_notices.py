"""Collect license/attribution text from checksum-verified Qt source archives.

Metadata only. Never extract arbitrary archive paths or runtime assets.
The source archives themselves are not replaced by these notices.
"""
import hashlib
import json
import re
import sys
import tarfile
from pathlib import Path, PurePosixPath

out = Path(sys.argv[1])
out.mkdir(parents=True, exist_ok=True)
entries = []
names = set()
for arg in sys.argv[2:]:
    archive = Path(arg)
    module = archive.name.split("-everywhere-src-")[0]
    if module not in {"qtbase", "qtsvg"}:
        raise SystemExit("Unexpected module")
    with tarfile.open(archive, "r:xz") as tar:
        for member in tar:
            path = PurePosixPath(member.name)
            if path.is_absolute() or ".." in path.parts or len(path.parts) < 2:
                continue
            name = path.name
            parts = path.parts[1:]
            license_dir = "LICENSES" in parts
            metadata = name in {"qt_attribution.json", "REUSE.toml", ".reuse.toml"}
            license_text = bool(re.fullmatch(r"(?:LICENSE|COPYING|COPYRIGHT|NOTICE|LICENCE)(?:[._-][A-Za-z0-9_.-]+)?", name, re.I))
            if not (license_dir or metadata or license_text) or not member.isfile():
                continue
            if member.size > 2 * 1024 * 1024:
                raise SystemExit(f"Unexpected large notice: {member.name}")
            # Reject nontext files, including font and image assets.
            data = tar.extractfile(member).read()
            if b"\0" in data:
                continue
            try:
                data.decode("utf-8")
            except UnicodeDecodeError:
                data.decode("latin-1")
            target = Path(module, *parts)
            key = target.as_posix()
            if key in names:
                raise SystemExit(f"Duplicate notice path: {key}")
            names.add(key)
            dest = out / target
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(data)
            entries.append({"path": key, "sha256": hashlib.sha256(data).hexdigest(), "bytes": len(data)})
if not entries:
    raise SystemExit("No source notices found")
(out / "notice-index.json").write_text(json.dumps(sorted(entries, key=lambda e: e["path"]), indent=2) + "\n", encoding="utf-8")
print(f"Collected {len(entries)} source notice files for review")
