"""Fast fail-closed checks of the standalone shell recipes; no Qt download."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent
QT = ROOT / "rebuild_qt.sh"
SITE = ROOT / "rebuild_site.sh"


class RecipeTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.bin = self.root / "bin"
        self.bin.mkdir()
        self.host = self.root / "host"
        self.host.mkdir()
        self.work = self.root / "work"
        self.prefix = self.root / "install"
        self.archives = self.root / "archives"
        self.archives.mkdir()
        self.env = dict(os.environ, PATH=str(self.bin) + os.pathsep + os.environ["PATH"])
        self.mock("emcc", "echo 'bc569045b14c3fa7b960734ed2c50da7b20adea4'")
        # A local-source failure must never fall back to network or a build.
        for name in ("curl", "tar", "cmake", "ninja"):
            self.mock(name, "touch " + str(self.root / "unexpected") + "\nexit 99")

    def mock(self, name, body):
        tool = self.bin / name
        tool.write_text("#!/bin/sh\n" + body + "\n")
        tool.chmod(0o755)

    def call(self, script, *args):
        return subprocess.run(["bash", str(script), *map(str, args)], cwd=self.root,
                              env=self.env, text=True, capture_output=True, timeout=10)

    def test_shell_syntax(self):
        for script in (QT, SITE):
            self.assertEqual(subprocess.run(["bash", "-n", str(script)]).returncode, 0)

    def test_bad_argument_count(self):
        for script in (QT, SITE):
            self.assertEqual(self.call(script).returncode, 2)

    def test_existing_workspace_rejected(self):
        self.work.mkdir()
        sentinel = self.work / "sentinel"
        sentinel.write_text("keep")
        self.assertNotEqual(self.call(QT, self.work, self.host, self.prefix).returncode, 0)
        self.assertEqual(sentinel.read_text(), "keep")
        self.assertFalse((self.root / "unexpected").exists())

    def test_local_archive_missing(self):
        result = self.call(QT, self.work, self.host, self.prefix, self.archives)
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse((self.root / "unexpected").exists())

    def test_local_archive_checksum_mismatch(self):
        (self.archives / "qtbase-everywhere-src-6.12.1.tar.xz").write_bytes(b"incorrect archive")
        result = self.call(QT, self.work, self.host, self.prefix, self.archives)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("FAILED", result.stdout + result.stderr)
        self.assertFalse((self.root / "unexpected").exists())
        self.assertFalse(self.prefix.exists())

    def test_local_archive_symlink_rejected(self):
        target = self.root / "archive"
        target.write_bytes(b"data")
        (self.archives / "qtbase-everywhere-src-6.12.1.tar.xz").symlink_to(target)
        self.assertNotEqual(self.call(QT, self.work, self.host, self.prefix, self.archives).returncode, 0)
        self.assertFalse((self.work / "qtbase-everywhere-src-6.12.1.tar.xz").exists())
        self.assertFalse((self.root / "unexpected").exists())

    def test_missing_target_kit(self):
        self.prefix.mkdir()
        result = self.call(SITE, self.prefix, self.host, self.work,
                           self.root / "site", self.root)
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse((self.root / "unexpected").exists())


if __name__ == "__main__":
    unittest.main()
