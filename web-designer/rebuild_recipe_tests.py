"""Fast fail-closed checks of the standalone shell recipes; no Qt download."""
import os
import hashlib
import io
import tarfile
from pathlib import Path
from extract_project_source import extract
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


class ProjectArchiveTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.archive = self.root / "project.tar.gz"
        self.dest = self.root / "source"
        self.commit = "a" * 40

    def make_archive(self, extra=None, commit=True):
        names = ["CMakeLists.txt", "LICENSE", "LICENSE-MIT-legacy.txt", "NOTICE.md",
                 "web-designer/package_site.py", "web-designer/rebuild_site.sh"]
        headers = {"comment": self.commit} if commit else {}
        with tarfile.open(self.archive, "w:gz", format=tarfile.PAX_FORMAT,
                          pax_headers=headers) as out:
            for name in names:
                content = b"fixture"
                member = tarfile.TarInfo("Lards-Speedometer/" + name)
                member.size = len(content)
                out.addfile(member, io.BytesIO(content))
            if extra is not None:
                out.addfile(extra)
        return hashlib.sha256(self.archive.read_bytes()).hexdigest()

    def test_exact_archive_without_git(self):
        self.assertEqual(extract(self.archive, self.make_archive(), self.dest), self.commit)
        self.assertFalse((self.dest / "Lards-Speedometer/.git").exists())
        self.assertEqual((self.dest / "Lards-Speedometer/LICENSE").read_bytes(), b"fixture")

    def test_wrong_hash(self):
        self.make_archive()
        with self.assertRaises(ValueError):
            extract(self.archive, "0" * 64, self.dest)
        self.assertFalse(self.dest.exists())

    def test_missing_identity(self):
        with self.assertRaises(ValueError):
            extract(self.archive, self.make_archive(commit=False), self.dest)
        self.assertFalse(self.dest.exists())

    def test_unsafe_members(self):
        for name in ("Lards-Speedometer/../outside", "/absolute", "Lards-Speedometer/LICENSE"):
            with self.subTest(name=name), self.assertRaises(ValueError):
                extract(self.archive, self.make_archive(tarfile.TarInfo(name)), self.dest)
            self.assertFalse(self.dest.exists())
        link = tarfile.TarInfo("Lards-Speedometer/link")
        link.type = tarfile.SYMTYPE
        link.linkname = "../outside"
        with self.assertRaises(ValueError):
            extract(self.archive, self.make_archive(link), self.dest)
        self.assertFalse(self.dest.exists())

    def test_existing_destination(self):
        self.dest.mkdir()
        with self.assertRaises(ValueError):
            extract(self.archive, self.make_archive(), self.dest)


if __name__ == "__main__":
    unittest.main()
