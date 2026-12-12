"""Fast synthetic tests for vendor and source-built notice staging."""
import hashlib
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).resolve().with_name("stage_distribution_notices.py")
SHA = "a" * 40
BASE = "5af1a37e31a869cd6eb8a73d82e2c71a450e6634"
SVG = "ce2d9787bf7c6e4d9ab79b33b99ebbcfec7aef00"
COMPILER = "bc569045b14c3fa7b960734ed2c50da7b20adea4"
SDK = "c9ef2c9d6000341d667a32a807ba47ca489d1e1b"
BUNDLE = "6eae703422b3962d1ed75e15f728ece57aad6bd6"
ARCHIVES = {
    "qtbase-everywhere-src-6.12.1.tar.xz": "cd837bb9fd631e20439a04eaa0c2f252f19ad92fdf5adf10229d0fbc2fab2d53",
    "qtsvg-everywhere-src-6.12.1.tar.xz": "6a7157a9a0556a129ae6582c7fbe57a0d6c0b83083cfcbd38d5d4a93b30c46e1",
}
RUNTIME = (
    "LICENSE", "system/lib/compiler-rt/LICENSE.TXT", "system/lib/libcxx/LICENSE.TXT",
    "system/lib/libcxxabi/LICENSE.TXT", "system/lib/libunwind/LICENSE.TXT",
    "system/lib/llvm-libc/LICENSE.TXT", "system/lib/mimalloc/LICENSE",
    "system/lib/libc/musl/COPYRIGHT",
    "third_party/leb128/LICENSE", "third_party/terser/LICENSE",
)


def put(root, name, content):
    path = root / name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content, encoding="utf-8")


class NoticeTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.site = self.root / "site"
        self.notices = self.root / "notices"
        self.review = self.root / "review"
        self.emsdk = self.root / "emsdk"
        put(self.site, "BUILD.txt", f"Source: {SHA}\n")
        put(self.site, "source.html", "<h2>Dependency source candidates</h2>")
        put(self.site, "index.html", "synthetic site")
        put(self.notices, "qtbase/LICENSES/GPL-3.0-only.txt", "synthetic notice")
        key = "qtbase/LICENSES/GPL-3.0-only.txt"
        data = (self.notices / key).read_bytes()
        self.index = [{"path": key, "bytes": len(data), "sha256": hashlib.sha256(data).hexdigest()}]
        self.references = {"declared_references": [key], "unresolved": [], "parse_issues": []}
        put(self.notices, "notice-index.json", json.dumps(self.index))
        put(self.notices, "reference-review.json", json.dumps(self.references))
        put(self.review, "emscripten-version.txt", COMPILER)
        put(self.review, "emsdk-commit.txt", SDK)
        put(self.review, "emscripten-releases-tags.json", json.dumps({"releases": {"5.0.5": BUNDLE}}))
        put(self.review, "link-command-archives.txt", "lib/libQt6Widgets.a\n")
        put(self.review, "linked-archive-sha256.txt", f"{'b' * 64}  lib/libQt6Widgets.a\n")
        put(self.review, "SOURCE-SHA256SUMS.txt", "".join(f"{h}  {n}\n" for n, h in ARCHIVES.items()))
        flags = {"CMAKE_BUILD_TYPE": "Release", "QT_FEATURE_static": "ON", "QT_FEATURE_thread": "OFF",
                 "QT_BUILD_TESTS": "FALSE", "QT_BUILD_EXAMPLES": "FALSE",
                 **{f"QT_FEATURE_system_{n}": "OFF" for n in ("freetype", "harfbuzz", "jpeg", "pcre2", "png", "zlib")}}
        for module in ("base", "svg"):
            put(self.review, f"{module}-CMakeCache.txt", "".join(f"{k}:STRING={v}\n" for k, v in flags.items()))
        for module, rev in (("qtbase", BASE), ("qtsvg", SVG)):
            sbom = {"metadata": {"component": {"externalReferences": [{"url": f"fixture@{rev}"}]}}}
            put(self.review, f"qt-sbom/{module}-6.12.1.cdx.json", json.dumps(sbom))
            for suffix in ("source.spdx", "spdx.json"):
                put(self.review, f"qt-sbom/{module}-6.12.1.{suffix}", "{}")
        for name in RUNTIME:
            put(self.emsdk / "upstream/emscripten", name, "synthetic runtime notice")

    def stage(self, mode="source-built", sha=SHA):
        args = [sys.executable, str(SCRIPT), *(str(p) for p in (self.site, self.notices, self.review, self.emsdk)), sha]
        if mode is not None:
            args.append(mode)
        return subprocess.run(args, capture_output=True, text=True)

    def verify_manifest(self):
        manifest = self.site / "SHA256SUMS.txt"
        seen = set()
        for line in manifest.read_text().splitlines():
            digest, name = line.split("  ", 1)
            self.assertNotIn(name, seen)
            seen.add(name)
            self.assertEqual(hashlib.sha256((self.site / name).read_bytes()).hexdigest(), digest)
        self.assertEqual(seen, {p.relative_to(self.site).as_posix() for p in self.site.rglob("*") if p.is_file() and p != manifest})

    def test_source_built_success(self):
        result = self.stage()
        self.assertEqual(result.returncode, 0, result.stderr)
        licenses = self.site / "licenses"
        self.assertEqual(json.loads((licenses / "qt-source-archive-hashes.json").read_text()), ARCHIVES)
        self.assertNotIn("qtbase", json.loads((licenses / "source-revisions.json").read_text()))
        self.assertFalse(list(licenses.glob("*.cdx.json")))
        self.assertIn('href="licenses/index.html"', (self.site / "source.html").read_text())
        self.verify_manifest()

    def test_vendor_default_success(self):
        result = self.stage(mode=None)
        self.assertEqual(result.returncode, 0, result.stderr)
        licenses = self.site / "licenses"
        self.assertEqual(json.loads((licenses / "source-revisions.json").read_text())["qtbase"], BASE)
        self.assertTrue((licenses / "qtbase-6.12.1.cdx.json").exists())
        self.assertFalse((licenses / "qt-source-archive-hashes.json").exists())
        self.verify_manifest()

    def test_wrong_commit(self):
        self.assertNotEqual(self.stage(sha="b" * 40).returncode, 0)
        self.assertFalse((self.site / "licenses").exists())

    def test_wrong_archive_digest(self):
        put(self.review, "SOURCE-SHA256SUMS.txt", "0" * 64 + "  qtbase-everywhere-src-6.12.1.tar.xz\n")
        self.assertNotEqual(self.stage().returncode, 0)

    def test_threads_enabled_rejected(self):
        path = self.review / "base-CMakeCache.txt"
        path.write_text(path.read_text().replace("QT_FEATURE_thread:STRING=OFF", "QT_FEATURE_thread:STRING=ON"))
        self.assertNotEqual(self.stage().returncode, 0)

    def test_corrupted_notice(self):
        put(self.notices, self.index[0]["path"], "tampered")
        self.assertNotEqual(self.stage().returncode, 0)

    def test_unresolved_notice(self):
        self.references["unresolved"] = ["missing"]
        put(self.notices, "reference-review.json", json.dumps(self.references))
        self.assertNotEqual(self.stage().returncode, 0)

    def test_escaping_notice_path(self):
        self.index[0]["path"] = "qtbase/../../escape.txt"
        put(self.notices, "notice-index.json", json.dumps(self.index))
        self.assertNotEqual(self.stage().returncode, 0)
        self.assertFalse((self.site / "escape.txt").exists())

    def test_missing_runtime_notice(self):
        (self.emsdk / "upstream/emscripten/LICENSE").unlink()
        self.assertNotEqual(self.stage().returncode, 0)

    def test_musl_notice_staged_in_both_modes(self):
        for mode in ("source-built", "vendor"):
            with self.subTest(mode=mode):
                result = self.stage(mode=mode)
                self.assertEqual(result.returncode, 0, result.stderr)
                name = "licenses/emscripten/system/lib/libc/musl/COPYRIGHT"
                self.assertEqual((self.site / name).read_text(), "synthetic runtime notice")
                self.verify_manifest()
                self.assertIn(name.removeprefix("licenses/"), (self.site / "licenses/index.html").read_text())
                import shutil
                shutil.rmtree(self.site / "licenses")

    def test_missing_musl_notice_rejected(self):
        (self.emsdk / "upstream/emscripten/system/lib/libc/musl/COPYRIGHT").unlink()
        result = self.stage()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Missing runtime notice: system/lib/libc/musl/COPYRIGHT", result.stderr)

    def test_wrong_vendor_revision(self):
        put(self.review, "qt-sbom/qtbase-6.12.1.cdx.json", json.dumps({"metadata":{"component":{"externalReferences":[]}}}))
        self.assertNotEqual(self.stage(mode="vendor").returncode, 0)

    def test_unknown_mode(self):
        self.assertNotEqual(self.stage(mode="unrecognized").returncode, 0)


if __name__ == "__main__":
    unittest.main()
