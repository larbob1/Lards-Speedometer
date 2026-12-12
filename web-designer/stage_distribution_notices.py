"""Stage reviewed-source metadata beside the candidate; does not authorize deployment."""
import hashlib
import html
import json
import re
import shutil
import sys
from pathlib import Path, PurePosixPath

site, notices, review, emsdk = map(Path, sys.argv[1:5])
sha = sys.argv[5]
mode = sys.argv[6] if len(sys.argv) == 7 else "vendor"
if len(sys.argv) not in (6, 7) or mode not in ("vendor", "source-built"):
    raise SystemExit("Expected vendor or source-built evidence mode")
expected = {
    "qtbase": "5af1a37e31a869cd6eb8a73d82e2c71a450e6634",
    "qtsvg": "ce2d9787bf7c6e4d9ab79b33b99ebbcfec7aef00",
    "emscripten": "bc569045b14c3fa7b960734ed2c50da7b20adea4",
    "emsdk": "c9ef2c9d6000341d667a32a807ba47ca489d1e1b",
    "emscripten-releases": "6eae703422b3962d1ed75e15f728ece57aad6bd6",
}
if not re.fullmatch("[a-f0-9]{40}", sha):
    raise SystemExit("Invalid project SHA")
if f"Source: {sha}" not in (site / "BUILD.txt").read_text():
    raise SystemExit("Candidate source mismatch")
qt_source_hashes = {
    "qtbase-everywhere-src-6.12.1.tar.xz": "cd837bb9fd631e20439a04eaa0c2f252f19ad92fdf5adf10229d0fbc2fab2d53",
    "qtsvg-everywhere-src-6.12.1.tar.xz": "6a7157a9a0556a129ae6582c7fbe57a0d6c0b83083cfcbd38d5d4a93b30c46e1",
}
if mode == "vendor":
    for module in ("qtbase", "qtsvg"):
        sbom = json.loads((review / "qt-sbom" / f"{module}-6.12.1.cdx.json").read_text())
        refs = sbom["metadata"]["component"]["externalReferences"]
        if not any(x["url"].endswith("@" + expected[module]) for x in refs):
            raise SystemExit(f"Unexpected Qt source revision: {module}")
else:
    recorded = {}
    for line in (review / "SOURCE-SHA256SUMS.txt").read_text().splitlines():
        digest, name = line.split()
        if name in recorded:
            raise SystemExit("Duplicate source archive entry")
        recorded[name] = digest
    if recorded != qt_source_hashes:
        raise SystemExit("Unexpected Qt source archive identities")
    required_flags = {
        "CMAKE_BUILD_TYPE": "Release",
        "QT_FEATURE_static": "ON",
        "QT_FEATURE_thread": "OFF",
        **{f"QT_FEATURE_system_{name}": "OFF" for name in
           ("freetype", "harfbuzz", "jpeg", "pcre2", "png", "zlib")},
    }
    for module in ("base", "svg"):
        cache = {}
        for line in (review / f"{module}-CMakeCache.txt").read_text().splitlines():
            match = re.fullmatch(r"([^:#=]+):[^=]+=(.*)", line)
            if match:
                cache[match[1]] = match[2]
        if any(cache.get(k) != v for k, v in required_flags.items()):
            raise SystemExit(f"Unexpected source-built Qt configuration: {module}")
        for key in ("QT_BUILD_TESTS", "QT_BUILD_EXAMPLES"):
            if cache.get(key) not in ("OFF", "FALSE"):
                raise SystemExit(f"Unexpected Qt configuration: {module}/{key}")
    # Source archive digests, not vendor SBOM Git revisions, identify this build.
    expected.pop("qtbase")
    expected.pop("qtsvg")
if expected["emscripten"] not in (review / "emscripten-version.txt").read_text():
    raise SystemExit("Unexpected Emscripten compiler revision")
if (review / "emsdk-commit.txt").read_text().strip() != expected["emsdk"]:
    raise SystemExit("Unexpected SDK installer revision")
tags = json.loads((review / "emscripten-releases-tags.json").read_text())
if tags["releases"]["5.0.5"] != expected["emscripten-releases"]:
    raise SystemExit("Unexpected Emscripten release bundle revision")

index = json.loads((notices / "notice-index.json").read_text())
references = json.loads((notices / "reference-review.json").read_text())
if references["unresolved"] or references["parse_issues"]:
    raise SystemExit("Qt attribution references require review")
destination = site / "licenses"
destination.mkdir()
seen = set()
for entry in index:
    key = entry["path"]
    relative = PurePosixPath(key)
    if relative.is_absolute() or ".." in relative.parts or relative.parts[0] not in ("qtbase", "qtsvg") or key in seen:
        raise SystemExit("Invalid notice index path")
    seen.add(key)
    src = notices / key
    if src.is_symlink() or not src.is_file():
        raise SystemExit("Invalid notice file")
    data = src.read_bytes()
    if len(data) != entry["bytes"] or hashlib.sha256(data).hexdigest() != entry["sha256"]:
        raise SystemExit(f"Notice mismatch: {key}")
    target = destination / key
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(data)
if not seen or not set(references["declared_references"]).issubset(seen):
    raise SystemExit("Incomplete notice index")

# Use license files from the installed compiler, not another release.
runtime = emsdk / "upstream" / "emscripten"
runtime_notices = [
    "LICENSE", "system/lib/compiler-rt/LICENSE.TXT", "system/lib/libcxx/LICENSE.TXT",
    "system/lib/libcxxabi/LICENSE.TXT", "system/lib/libunwind/LICENSE.TXT",
    "system/lib/llvm-libc/LICENSE.TXT", "system/lib/mimalloc/LICENSE",
    "system/lib/libc/musl/COPYRIGHT",
    "third_party/leb128/LICENSE", "third_party/terser/LICENSE",
]
for key in runtime_notices:
    src = runtime / key
    if not src.is_file() or src.is_symlink():
        raise SystemExit(f"Missing runtime notice: {key}")
    data = src.read_bytes()
    if not data or b"\0" in data:
        raise SystemExit(f"Invalid runtime notice: {key}")
    target = destination / "emscripten" / key
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(data)

for name in ("notice-index.json", "reference-review.json"):
    shutil.copyfile(notices / name, destination / name)
if mode == "vendor":
    for module in ("qtbase", "qtsvg"):
        for suffix in ("cdx.json", "source.spdx", "spdx.json"):
            name = f"{module}-6.12.1.{suffix}"
            shutil.copyfile(review / "qt-sbom" / name, destination / name)
else:
    for name in ("SOURCE-SHA256SUMS.txt", "base-CMakeCache.txt",
                 "svg-CMakeCache.txt", "linked-archive-sha256.txt"):
        shutil.copyfile(review / name, destination / name)
    (destination / "qt-source-archive-hashes.json").write_text(
        json.dumps(qt_source_hashes, indent=2) + "\n")
    (destination / "qt-build-origin.txt").write_text(
        "Source-built Qt 6.12.1; configuration and archive references are evidence, not a complete SBOM.\n")
for name in ("emscripten-version.txt", "emsdk-commit.txt", "link-command-archives.txt"):
    shutil.copyfile(review / name, destination / name)
(destination / "source-revisions.json").write_text(json.dumps(expected, indent=2) + "\n")

# Preserve staging disclaimer until corresponding-source review is signed off.
links = []
for file in sorted(destination.rglob("*")):
    if file.is_file():
        path = file.relative_to(destination).as_posix()
        links.append(f'<li><a href="{html.escape(path, quote=True)}">{html.escape(path)}</a></li>')
(destination / "index.html").write_text(
    '<!doctype html><html lang="en"><meta charset="utf-8"><title>Dependency notices</title>'
    '<h1>Dependency notices (staging)</h1><p><a href="../source.html">Source and licenses</a></p>'
    '<p>Collected from checksum-verified Qt sources and the installed Emscripten toolchain. '
    'Presence here does not prove a component is linked or complete the corresponding-source review.</p><ul>'
    + "\n".join(links) + "</ul></html>\n", encoding="utf-8")
source = site / "source.html"
page = source.read_text()
page = page.replace("<h2>Dependency source candidates</h2>", '<h2>Dependency source candidates</h2><p><a href="licenses/index.html">Dependency license notices and source inventory</a></p>')
page = page.replace("emscripten/tree/5.0.5", "emscripten/tree/" + expected["emscripten"])
page = page.replace("emsdk/tree/5.0.5", "emsdk/tree/" + expected["emsdk"])
source.write_text(page, encoding="utf-8")
manifest = site / "SHA256SUMS.txt"
files = sorted(p for p in site.rglob("*") if p.is_file() and p != manifest)
manifest.write_text("".join(f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.relative_to(site).as_posix()}\n" for p in files), encoding="ascii")
print(f"Staged {len(index)} Qt notice files and {len(runtime_notices)} Emscripten notices; deployment remains gated.")
