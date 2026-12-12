"""Synthetic fixtures for the read-only COFF archive inspector."""
import struct
import unittest
from audit_import_library import inspect


def member(name, data):
    header = f"{name:<16}{0:<12}{0:<6}{0:<6}{0:<8}{len(data):<10}\x60\n".encode("ascii")
    return header + data + (b"\n" if len(data) % 2 else b"")


def short_import(dll=b"imgui.dll", machine=0x8664):
    payload = b"example\0" + dll + b"\0"
    return struct.pack("<HHHHIIHH", 0, 0xffff, 0, machine, 0, len(payload), 0, 0) + payload


def ordinary(flags):
    header = struct.pack("<HHIIIHH", 0x8664, 1, 0, 0, 0, 0, 0)
    section = bytearray(40)
    section[:6] = b".idata"
    struct.pack_into("<I", section, 36, flags)
    return header + section


def archive(*members):
    return b"!<arch>\n" + b"".join(members)


class ImportAuditTests(unittest.TestCase):
    def test_import_and_descriptor(self):
        result = inspect(archive(member("/", b"index"), member("imgui.dll/", short_import()),
                                 member("imgui.dll/", ordinary(0x40000040))))
        self.assertEqual(result["import_dlls"], ["imgui.dll"])
        self.assertEqual(result["import_count"], 1)
        self.assertEqual(result["ordinary_objects"], 1)
        self.assertEqual(result["executable_sections"], [])

    def test_executable_section_reported(self):
        result = inspect(archive(member("imgui.dll/", short_import()),
                                 member("other/", ordinary(0x20000020))))
        self.assertEqual(result["executable_sections"][0]["section"], ".idata")

    def test_wrong_machine(self):
        with self.assertRaises(ValueError):
            inspect(archive(member("imgui.dll/", short_import(machine=0x14c))))

    def test_truncated_member(self):
        with self.assertRaises(ValueError):
            inspect(archive(member("imgui.dll/", short_import()))[:-2])

    def test_invalid_magic(self):
        with self.assertRaises(ValueError):
            inspect(b"not an archive")

    def test_no_import_objects(self):
        with self.assertRaises(ValueError):
            inspect(archive(member("only/", ordinary(0x40000040))))


if __name__ == "__main__":
    unittest.main()
