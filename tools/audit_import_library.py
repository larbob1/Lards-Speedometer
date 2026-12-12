"""Inspect a pinned MS COFF archive without executing or extracting members.

Short import objects describe DLL imports. Ordinary COFF members are inventoried
by section; this is structural evidence, not a complete linkage or legal audit.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path


def inspect(data):
    if not data.startswith(b"!<arch>\n"):
        raise ValueError("not a COFF archive")
    records = []
    pos = 8
    while pos < len(data):
        if pos + 60 > len(data):
            raise ValueError("truncated archive header")
        header = data[pos:pos + 60]
        if header[58:] != b"\x60\n":
            raise ValueError("bad archive member header")
        name = header[:16].decode("ascii").strip()
        size = int(header[48:58].decode("ascii").strip())
        start = pos + 60
        end = start + size
        if size < 0 or end > len(data) or end + size % 2 > len(data):
            raise ValueError("invalid member length")
        body = data[start:end]
        pos = end + size % 2
        record = {"name": name, "bytes": size, "sha256": hashlib.sha256(body).hexdigest()}
        if name in ("/", "//", "/SYM64/"):
            record["kind"] = "archive-index"
        elif body.startswith(b"\0\0\xff\xff"):
            if len(body) < 20:
                raise ValueError("truncated import header")
            sig1, sig2, version, machine, stamp, payload_size, hint, flags = struct.unpack_from("<HHHHIIHH", body)
            if version != 0 or machine != 0x8664 or payload_size != len(body) - 20:
                raise ValueError("unexpected short import object")
            fields = body[20:].split(b"\0")
            if len(fields) < 3 or fields[-1] or not fields[0] or not fields[1]:
                raise ValueError("invalid import strings")
            record.update(kind="short-import", symbol=fields[0].decode("ascii"),
                          dll=fields[1].decode("ascii"), import_type=flags & 3,
                          name_type=(flags >> 2) & 7)
        else:
            if len(body) < 20:
                raise ValueError("truncated COFF object")
            machine, count, _, _, _, optsize, _ = struct.unpack_from("<HHIIIHH", body)
            if machine != 0x8664 or optsize or not count or 20 + 40 * count > len(body):
                raise ValueError("unexpected ordinary COFF object")
            sections = []
            for i in range(count):
                offset = 20 + i * 40
                section = body[offset:offset + 40]
                label = section[:8].rstrip(b"\0").decode("ascii")
                raw_size = struct.unpack_from("<I", section, 16)[0]
                characteristics = struct.unpack_from("<I", section, 36)[0]
                sections.append({"name": label, "bytes": raw_size,
                                 "characteristics": f"{characteristics:08x}",
                                 "code_or_executable": bool(characteristics & 0x20000020)})
            record.update(kind="coff-object", sections=sections)
        records.append(record)
    imports = [r for r in records if r["kind"] == "short-import"]
    if not imports:
        raise ValueError("no short import objects")
    return {"sha256": hashlib.sha256(data).hexdigest(), "members": records,
            "import_count": len(imports),
            "import_dlls": sorted({r["dll"].lower() for r in imports}),
            "ordinary_objects": sum(r["kind"] == "coff-object" for r in records),
            "executable_sections": [
                {"member": r["name"], "section": s["name"], "bytes": s["bytes"]}
                for r in records if r["kind"] == "coff-object" for s in r["sections"]
                if s["code_or_executable"]
            ]}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("library", type=Path)
    parser.add_argument("report", type=Path)
    args = parser.parse_args()
    data = args.library.read_bytes()
    if len(data) > 32 * 1024 * 1024:
        raise SystemExit("unexpectedly large import library")
    report = inspect(data)
    args.report.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    if report["import_dlls"] != ["imgui.dll"]:
        raise SystemExit("unexpected imported DLL")
    print(f"Recorded {report['import_count']} short import records and "
          f"{report['ordinary_objects']} ordinary COFF objects; "
          f"{len(report['executable_sections'])} code/executable sections require inspection")


if __name__ == "__main__":
    main()
