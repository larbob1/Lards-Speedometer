import hashlib
import tempfile
import unittest
from pathlib import Path
from collect_mod_diagnostics import collect, log_report, MAX_LOG_TAIL

MANIFEST = 'id = "lards-speedo"\nentry = "LardsSpeedo.dll"\nversion = "0.1.0"\napi = 1\ngames = ["1794606036"]\nenabled = false\n'


class CollectorTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.mod = self.root / "mod"
        self.mod.mkdir()
        (self.mod / "mod.toml").write_text(MANIFEST)

    def test_manifest_and_dll(self):
        dll = self.mod / "LardsSpeedo.dll"
        dll.write_bytes(b"synthetic")
        result = collect(self.mod)
        self.assertEqual(result["dll_sha256"], hashlib.sha256(b"synthetic").hexdigest())
        self.assertFalse(result["manifest"]["enabled"])
        self.assertIsNone(result["log"])

    def test_no_dll(self):
        self.assertIsNone(collect(self.mod)["dll_sha256"])

    def test_wrong_mod(self):
        (self.mod / "mod.toml").write_text(MANIFEST.replace("lards-speedo", "another-mod"))
        with self.assertRaises(ValueError):
            collect(self.mod)

    def test_unsafe_entry(self):
        (self.mod / "mod.toml").write_text(MANIFEST.replace("LardsSpeedo.dll", "../other.dll"))
        with self.assertRaises(ValueError):
            collect(self.mod)

    def test_dll_symlink(self):
        target = self.root / "other"
        target.write_bytes(b"other")
        (self.mod / "LardsSpeedo.dll").symlink_to(target)
        with self.assertRaises(ValueError):
            collect(self.mod)

    def test_log_summary_no_raw_text(self):
        log = self.root / "loader.log"
        log.write_text("LardsSpeedo: failed to load private/path\n"
                       "Speedometer load refused: game build not on compatibility allowlist\n"
                       "Unrelated: failed to load private/token\n")
        report = collect(self.mod, log)
        self.assertEqual(report["log"]["mod_related_lines"], 2)
        self.assertEqual(report["log"]["known_message_counts"]["unsupported_build"], 1)
        self.assertEqual(report["log"]["known_message_counts"]["loader_rejection"], 1)
        self.assertNotIn("private", repr(report))

    def test_unprefixed_adapter_messages(self):
        log = self.root / "loader.log"
        log.write_text(
            "Speedometer registration refused: F4 key\n"
            "Speedometer load failed: initialization exception\n"
            "Speedometer load refused: adapter state already exists\n"
            "Speedometer tick failed; disabled until restart\n"
            "Speedometer overlay failed; disabled until restart\n"
            "Speedometer configuration could not be saved\n"
            "Speedometer configuration retry failed\n"
            "Speedometer configuration retry succeeded\n"
        )
        report = log_report(log)
        self.assertEqual(report["mod_related_lines"], 8)
        counts = report["known_message_counts"]
        self.assertEqual(counts["registration_refused"], 1)
        self.assertEqual(counts["initialization_failure"], 2)
        self.assertEqual(counts["overlay_or_tick_failure"], 2)
        self.assertEqual(counts["configuration_save_failure"], 2)

    def test_unattributed_generic_messages_excluded(self):
        log = self.root / "loader.log"
        log.write_text(
            "Other mod: registration refused: F4 key\n"
            "Native signatures unavailable\n"
            "Other mod: configuration retry failed\n"
            "Other mod: tick failed; disabled until restart\n"
            "Speedometer reading updated\n"
            "LardsSpeedo: Native signatures unavailable\n"
        )
        report = log_report(log)
        self.assertEqual(report["mod_related_lines"], 1)
        self.assertEqual(report["known_message_counts"]["native_signatures"], 1)

    def test_bounded_log_tail(self):
        log = self.root / "loader.log"
        log.write_bytes(b"LardsSpeedo: failed to load\n" + b"x" * MAX_LOG_TAIL +
                        b"\nLardsSpeedo: experimental adapter initialized\n")
        report = log_report(log)
        self.assertTrue(report["tail_only"])
        self.assertEqual(report["bytes_read"], MAX_LOG_TAIL)
        self.assertEqual(report["known_message_counts"]["initialized"], 1)
        self.assertEqual(report["known_message_counts"]["loader_rejection"], 0)


if __name__ == "__main__":
    unittest.main()
