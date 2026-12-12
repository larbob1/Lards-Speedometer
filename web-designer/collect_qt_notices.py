"""Collect checksum-verified Qt source notices, including attribution references.

Metadata only. Never extract arbitrary archive paths or runtime assets.
"""
import hashlib
import json
import posixpath
import re
import sys
import tarfile
from pathlib import Path, PurePosixPath

out = Path(sys.argv[1])
out.mkdir(parents=True, exist_ok=True)
entries = []
names = set()
references = set()
issues = []
required = {
    "qtbase/src/3rdparty/freetype/BDF-LICENSE.txt",
    "qtbase/src/3rdparty/freetype/PCF-LICENSE.txt",
    "qtbase/src/3rdparty/freetype/ZLIB-LICENSE.txt",
    "qtbase/src/3rdparty/libjpeg/ijg-license.txt",
    "qtbase/src/3rdparty/wasm/DEJAVU-LICENSE",
}


def safe_parts(name):
    path = PurePosixPath(name)
    if path.is_absolute() or ".." in path.parts or len(path.parts) < 2:
        return None
    return path.parts


def read_text(tar, member):
    if not member.isfile():
        return None
    if member.size > 2 * 1024 * 1024:
        raise SystemExit(f"Unexpected large notice: {member.name}")
    data = tar.extractfile(member).read()
    if any(b < 32 and b not in (9, 10, 13, 12) for b in data):
        return None
    return data


for arg in sys.argv[2:]:
    archive = Path(arg)
    module = archive.name.split("-everywhere-src-")[0]
    if module not in {"qtbase", "qtsvg"}:
        raise SystemExit("Unexpected module")
    # First pass: resolve explicit license references within the same archive.
    with tarfile.open(archive, "r:xz") as tar:
        for member in tar:
            parts = safe_parts(member.name)
            if not parts or parts[-1] != "qt_attribution.json":
                continue
            data = read_text(tar, member)
            if data is None:
                issues.append(f"Unreadable attribution: {member.name}")
                continue
            try:
                records = json.loads(data, strict=False)
            except (ValueError, UnicodeError) as exc:
                issues.append(f"Invalid attribution {member.name}: {exc}")
                continue
            for record in records if isinstance(records, list) else [records]:
                if not isinstance(record, dict):
                    continue
                for field in ("LicenseFile", "LicenseFiles"):
                    values = record.get(field) or []
                    for value in [values] if isinstance(values, str) else values:
                        if not isinstance(value, str) or not value:
                            continue
                        if PurePosixPath(value).is_absolute() or "\\" in value:
                            issues.append(f"Unsafe notice reference: {member.name}: {value}")
                            continue
                        normalized = posixpath.normpath(posixpath.join(posixpath.dirname(member.name), value))
                        target = safe_parts(normalized)
                        if not target or target[0] != parts[0]:
                            issues.append(f"Out-of-module reference: {member.name}: {value}")
                            continue
                        references.add(PurePosixPath(module, *target[1:]).as_posix())
    # Second pass: collect conventional notices plus exact declared references.
    with tarfile.open(archive, "r:xz") as tar:
        for member in tar:
            parts = safe_parts(member.name)
            if not parts:
                continue
            name = parts[-1]
            relative = parts[1:]
            key = PurePosixPath(module, *relative).as_posix()
            metadata = name in {"qt_attribution.json", "REUSE.toml", ".reuse.toml"}
            license_text = bool(re.fullmatch(r"(?:LICENSE|COPYING|COPYRIGHT|NOTICE|LICENCE)(?:[._-][A-Za-z0-9_.-]+)?", name, re.I))
            if not ("LICENSES" in relative or metadata or license_text or key in references):
                continue
            # Do not copy font files, images or executable assets.
            if PurePosixPath(name).suffix.lower() in {".ttf", ".otf", ".woff", ".woff2", ".png", ".jpg", ".svg", ".wasm", ".exe", ".dll", ".a"}:
                continue
            data = read_text(tar, member)
            if data is None:
                continue
            if key in names:
                raise SystemExit(f"Duplicate notice path: {key}")
            names.add(key)
            dest = out / Path(module, *relative)
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(data)
            entries.append({"path": key, "sha256": hashlib.sha256(data).hexdigest(), "bytes": len(data)})

if not entries:
    raise SystemExit("No source notices found")
missing = sorted(references - names)
(out / "notice-index.json").write_text(json.dumps(sorted(entries, key=lambda e: e["path"]), indent=2) + "\n", encoding="utf-8")
(out / "reference-review.json").write_text(json.dumps({"declared_references": sorted(references), "unresolved": missing, "parse_issues": issues}, indent=2) + "\n", encoding="utf-8")
print(f"Collected {len(entries)} source notice files for review; {len(references)} declared references, {len(missing)} unresolved, {len(issues)} parse issues")
for item in missing + issues:
    print(f"REVIEW: {item}")
if "qtbase" in {Path(a).name.split("-everywhere-src-")[0] for a in sys.argv[2:]}:
    absent = required - names
    if absent:
        raise SystemExit("Missing required linked-component notices: " + ", ".join(sorted(absent)))
