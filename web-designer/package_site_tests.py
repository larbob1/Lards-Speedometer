"""Synthetic regression tests for the production site packager."""
import hashlib
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).resolve().with_name("package_site.py")
SHA = "a" * 40


class PackageTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.build = self.root / "build"
        self.build.mkdir()
        self.site = self.root / "site"
        (self.root / "LICENSE").write_text("Synthetic fixture license")
        (self.root / "LICENSE-MIT-legacy.txt").write_text("Synthetic old notice")
        (self.root / "NOTICE.md").write_text("Synthetic licensing policy")
        for name in ("speedo_designer.js", "speedo_designer.wasm", "qtloader.js"):
            (self.build / name).write_bytes(b"synthetic")
        (self.build / "speedo_designer.html").write_text(
            '<html><head><title>Qt</title><script src="qtloader.js"></script>'
            '<script src="speedo_designer.js"></script></head><body></body></html>'
        )

    def run_package(self, sha=SHA):
        return subprocess.run(
            [sys.executable, str(SCRIPT), str(self.build), str(self.site), sha],
            cwd=self.root, capture_output=True, text=True
        )

    def test_valid_site(self):
        result = self.run_package()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("Lard's Speedo Designer", (self.site / "index.html").read_text())
        self.assertTrue((self.site / ".nojekyll").exists())
        self.assertIn(SHA, (self.site / "BUILD.txt").read_text())
        self.assertIn('href="source.html"', (self.site / "index.html").read_text())
        source_page = (self.site / "source.html").read_text()
        self.assertIn(SHA, source_page)
        self.assertIn("qtsvg-everywhere-src-6.12.1.tar.xz", source_page)
        self.assertIn(SHA, (self.site / "PROJECT-SOURCE.txt").read_text())
        self.assertTrue((self.site / "LICENSE-MIT-legacy.txt").exists())
        for line in (self.site / "SHA256SUMS.txt").read_text().splitlines():
            digest, filename = line.split("  ", 1)
            self.assertEqual(digest, hashlib.sha256((self.site / filename).read_bytes()).hexdigest())

    def test_missing_wasm(self):
        (self.build / "speedo_designer.wasm").unlink()
        self.assertNotEqual(self.run_package().returncode, 0)

    def test_test_instrumentation_rejected(self):
        (self.build / "speedo_designer.js").write_bytes(b"speedo_test_command")
        self.assertNotEqual(self.run_package().returncode, 0)

    def test_invalid_commit(self):
        self.assertNotEqual(self.run_package("main").returncode, 0)
        self.assertFalse(self.site.exists())

    def test_bad_loader(self):
        (self.build / "speedo_designer.html").write_text("<html><head><title>Qt</title></head></html>")
        self.assertNotEqual(self.run_package().returncode, 0)

    def test_existing_destination(self):
        self.site.mkdir()
        marker = self.site / "existing"
        marker.write_text("keep")
        self.assertNotEqual(self.run_package().returncode, 0)
        self.assertEqual(marker.read_text(), "keep")


if __name__ == "__main__":
    unittest.main()
