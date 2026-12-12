"""Check a production-shaped web artifact before deployment preparation.

A pass verifies file identity and structure only; it never authorizes publication.
"""
import argparse
import hashlib
import re
from pathlib import Path, PurePosixPath

REQUIRED = {
    ".nojekyll", "index.html", "speedo_designer.js", "speedo_designer.wasm",
    "qtloader.js", "BUILD.txt", "PROJECT-LICENSE.txt", "LICENSE-MIT-legacy.txt",
    "NOTICE.md", "PROJECT-SOURCE.txt", "source.html", "licenses/index.html",
    "licenses/notice-index.json", "licenses/reference-review.json",
    "licenses/source-revisions.json", "licenses/qt-source-archive-hashes.json",
    "licenses/qt-build-origin.txt", "licenses/linked-archive-sha256.txt",
    "licenses/emscripten/system/lib/libc/musl/COPYRIGHT",
}
ROOT_OPTIONAL = {"qtlogo.svg", "speedo_designer.data"}
MANIFEST = "SHA256SUMS.txt"


def verify(site, commit):
    if not re.fullmatch("[a-f0-9]{40}", commit):
        raise ValueError("expected exact project commit")
    if site.is_symlink() or not site.is_dir():
        raise ValueError("invalid site root")
    actual = set()
    for path in site.rglob("*"):
        relative = path.relative_to(site).as_posix()
        if path.is_symlink() or ".git" in path.relative_to(site).parts:
            raise ValueError(f"unsafe artifact entry: {relative}")
        if path.is_dir():
            continue
        if not path.is_file() or path.stat().st_nlink != 1:
            raise ValueError(f"not an independent regular file: {relative}")
        if relative != MANIFEST:
            actual.add(relative)
    if not REQUIRED <= actual:
        raise ValueError(f"missing required files: {sorted(REQUIRED - actual)}")
    for name in actual:
        if name not in REQUIRED | ROOT_OPTIONAL and not name.startswith("licenses/"):
            raise ValueError(f"unexpected site file: {name}")
        if name.startswith("licenses/") and Path(name).suffix.lower() in {
            ".wasm", ".js", ".dll", ".exe", ".a", ".lib", ".ttf", ".otf", ".woff", ".woff2"
        }:
            raise ValueError(f"unexpected binary in notice directory: {name}")
    expected = {}
    for line in (site / MANIFEST).read_text(encoding="ascii").splitlines():
        match = re.fullmatch(r"([a-f0-9]{64})  (.+)", line)
        if not match:
            raise ValueError("malformed manifest entry")
        digest, name = match.groups()
        path = PurePosixPath(name)
        if path.is_absolute() or ".." in path.parts or "\\" in name or path.as_posix() != name or name in expected:
            raise ValueError(f"unsafe or duplicate manifest entry: {name}")
        expected[name] = digest
    if set(expected) != actual:
        raise ValueError("manifest and artifact file set differ")
    for name, digest in expected.items():
        with (site / name).open("rb") as stream:
            if hashlib.file_digest(stream, "sha256").hexdigest() != digest:
                raise ValueError(f"checksum mismatch: {name}")
    if (site / "BUILD.txt").read_text().splitlines()[0] != f"Source: {commit}":
        raise ValueError("build identity does not match reviewed commit")
    if commit not in (site / "PROJECT-SOURCE.txt").read_text() or commit not in (site / "source.html").read_text():
        raise ValueError("source identity missing from public source references")
    if not (site / "speedo_designer.wasm").stat().st_size or not (site / "speedo_designer.js").stat().st_size:
        raise ValueError("empty browser binary")
    for name in ("speedo_designer.wasm", "speedo_designer.js", "index.html"):
        data = (site / name).read_bytes()
        if any(marker in data for marker in (b"speedo_test_command", b"__speedoTestInvoke", b"speedo-test-import", b"speedo-test-export")):
            raise ValueError("instrumented test target in production site")
    return len(actual)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("site", type=Path)
    parser.add_argument("commit")
    args = parser.parse_args()
    print(f"Verified {verify(args.site, args.commit)} artifact files; publication remains gated.")


if __name__ == "__main__":
    main()
