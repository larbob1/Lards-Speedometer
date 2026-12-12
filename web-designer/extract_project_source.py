"""Extract a checksum-verified project Git archive into a new directory."""
import argparse
import hashlib
import io
from pathlib import Path, PurePosixPath
import re
import tarfile

MAX_ARCHIVE = 64 * 1024 * 1024
MAX_UNPACKED = 128 * 1024 * 1024
ROOT = "Lards-Speedometer"


def extract(archive, digest, destination):
    if not re.fullmatch(r"[a-f0-9]{64}", digest):
        raise ValueError("Expected trusted archive SHA-256")
    if destination.exists() or destination.is_symlink():
        raise ValueError("Source destination must be new")
    with archive.open("rb") as source:
        data = source.read(MAX_ARCHIVE + 1)
    if len(data) > MAX_ARCHIVE or hashlib.sha256(data).hexdigest() != digest:
        raise ValueError("Project archive checksum or size mismatch")
    with tarfile.open(fileobj=io.BytesIO(data), mode="r:gz") as source:
        commit = source.pax_headers.get("comment", "")
        if not re.fullmatch(r"[a-f0-9]{40}", commit):
            raise ValueError("Missing Git archive commit identity")
        members = []
        seen = set()
        size = 0
        for member in source:
            path = PurePosixPath(member.name)
            if (path.is_absolute() or not path.parts or path.parts[0] != ROOT
                    or ".." in path.parts or ".git" in path.parts
                    or "\\" in member.name or str(path) in seen
                    or not (member.isfile() or member.isdir())):
                raise ValueError("Unexpected source archive member: " + member.name)
            seen.add(str(path))
            members.append(member)
            size += member.size
            if len(members) > 10000 or size > MAX_UNPACKED:
                raise ValueError("Source archive exceeds extraction limits")
        required = {ROOT + "/" + name for name in (
            "CMakeLists.txt", "LICENSE", "LICENSE-MIT-legacy.txt", "NOTICE.md",
            "web-designer/package_site.py", "web-designer/rebuild_site.sh")}
        regular_files = {str(PurePosixPath(m.name)) for m in members if m.isfile()}
        if not required.issubset(regular_files):
            raise ValueError("Incomplete project source archive")
        destination.mkdir(parents=True)
        source.extractall(destination, members=members, filter="data")
    return commit


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    parser.add_argument("sha256")
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    try:
        print(extract(args.archive, args.sha256, args.destination))
    except (OSError, ValueError, tarfile.TarError) as exc:
        parser.exit(1, str(exc) + "\n")


if __name__ == "__main__":
    main()
