"""Synthetic artifact checks; no WASM execution or publication."""
import hashlib
import os
import tempfile
import unittest
from pathlib import Path
from verify_site import REQUIRED, verify

SHA = "a" * 40


class VerifyTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.site = Path(tmp.name) / "site"
        self.site.mkdir()
        for name in REQUIRED:
            path = self.site / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text("synthetic")
        (self.site / "BUILD.txt").write_text(f"Source: {SHA}\n")
        for name in ("PROJECT-SOURCE.txt", "source.html"):
            (self.site / name).write_text(SHA)
        self.manifest()

    def manifest(self):
        files = sorted(p for p in self.site.rglob("*") if p.is_file() and p.name != "SHA256SUMS.txt")
        (self.site / "SHA256SUMS.txt").write_text("".join(
            f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.relative_to(self.site).as_posix()}\n" for p in files))

    def test_valid(self):
        self.assertEqual(verify(self.site, SHA), len(REQUIRED))

    def test_wrong_commit(self):
        with self.assertRaises(ValueError):
            verify(self.site, "b" * 40)

    def test_tampered(self):
        (self.site / "speedo_designer.wasm").write_bytes(b"changed")
        with self.assertRaises(ValueError):
            verify(self.site, SHA)

    def test_unlisted(self):
        (self.site / "licenses/extra.txt").write_text("extra")
        with self.assertRaises(ValueError):
            verify(self.site, SHA)

    def test_missing_license(self):
        (self.site / "licenses/index.html").unlink()
        self.manifest()
        with self.assertRaises(ValueError):
            verify(self.site, SHA)

    def test_missing_musl_notice_even_with_updated_manifest(self):
        (self.site / "licenses/emscripten/system/lib/libc/musl/COPYRIGHT").unlink()
        self.manifest()
        with self.assertRaisesRegex(ValueError, "musl/COPYRIGHT"):
            verify(self.site, SHA)

    def test_unexpected_file(self):
        (self.site / "test.html").write_text("extra")
        self.manifest()
        with self.assertRaises(ValueError):
            verify(self.site, SHA)

    def test_instrumentation(self):
        (self.site / "speedo_designer.js").write_text("__speedoTestInvoke")
        self.manifest()
        with self.assertRaises(ValueError):
            verify(self.site, SHA)

    def test_duplicate_manifest(self):
        manifest = self.site / "SHA256SUMS.txt"
        manifest.write_text(manifest.read_text() + manifest.read_text().splitlines()[0] + "\n")
        with self.assertRaises(ValueError):
            verify(self.site, SHA)

    def test_symlink(self):
        (self.site / "licenses/link.txt").symlink_to(self.site / "BUILD.txt")
        with self.assertRaises(ValueError):
            verify(self.site, SHA)

    def test_hardlink(self):
        os.link(self.site / "BUILD.txt", self.site / "licenses/link.txt")
        with self.assertRaises(ValueError):
            verify(self.site, SHA)


if __name__ == "__main__":
    unittest.main()
