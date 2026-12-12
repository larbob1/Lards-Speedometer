"""Read only an explicitly selected mod directory and optional loader log.

No game launch, discovery scan, installation, changes, raw log lines or paths
in the report. Unknown facts remain unknown. Requires Python 3.11+.
"""
import argparse
import hashlib
import json
import re
import stat
import tomllib
from pathlib import Path

MAX_MANIFEST = 65536
MAX_DLL = 64 * 1024 * 1024
MAX_LOG_TAIL = 1024 * 1024
MARKERS = {
    "initialized": ("experimental adapter initialized",),
    "unsupported_host": ("host not on compatibility allowlist",),
    "unsupported_build": ("game build not on compatibility allowlist",),
    "generic_compatibility_rejection": ("unsupported or incomplete host/game build",),
    "missing_game_information": ("host returned no game information", "incomplete game information"),
    "missing_identity": ("host identity missing", "game build identity missing"),
    "native_signatures": ("native signatures unavailable",),
    "missing_callbacks": ("required host callback missing",),
    "registration_refused": ("registration refused",),
    "overlay_or_tick_failure": ("overlay failed", "tick failed"),
    "configuration_save_failure": ("configuration could not be saved", "configuration retry failed"),
    "initialization_failure": ("load failed", "initial theme selection invalid", "mod directory unavailable", "adapter state already exists"),
    "loader_rejection": ("incompatible", "disabled", "rejected", "failed to load", "missing import"),
}
MOD_PATTERN = re.compile(r"lard['’]?s[ -]?speedo(?:meter)?", re.I)
# These are the adapter's own distinctive messages, even if the loader
# does not include the mod ID. Generic messages still require attribution.
ADAPTER_PATTERN = re.compile(
    r"\bspeedometer (?:load (?:refused|failed):|registration refused:|"
    r"(?:tick|overlay) failed; disabled until restart\b|"
    r"configuration (?:could not be saved|retry (?:failed|succeeded))\b)",
    re.I,
)


def checked_file(path, limit):
    info = path.lstat()
    if not stat.S_ISREG(info.st_mode) or info.st_size > limit:
        raise ValueError("Not a bounded regular file")
    return info


def manifest_report(folder):
    path = folder / "mod.toml"
    checked_file(path, MAX_MANIFEST)
    with path.open("rb") as stream:
        data = stream.read(MAX_MANIFEST + 1)
    if len(data) > MAX_MANIFEST:
        raise ValueError("Manifest exceeds limit")
    manifest = tomllib.loads(data.decode("utf-8"))
    if manifest.get("id") != "lards-speedo" or manifest.get("entry") != "LardsSpeedo.dll":
        raise ValueError("Not the expected speedometer manifest")
    version = manifest.get("version")
    api = manifest.get("api")
    games = manifest.get("games")
    return {
        "version": version if isinstance(version, str) and re.fullmatch(r"[0-9A-Za-z.+-]{1,40}", version) else None,
        "api": api if type(api) is int else None,
        "enabled": manifest.get("enabled") if type(manifest.get("enabled")) is bool else None,
        "games": games if isinstance(games, list) and len(games) <= 32 and
        all(isinstance(x, str) and re.fullmatch(r"[0-9]{1,20}", x) for x in games) else None,
    }


def log_report(path):
    info = path.lstat()
    if not stat.S_ISREG(info.st_mode):
        raise ValueError("Log must be a regular file, not a symlink")
    with path.open("rb") as stream:
        stream.seek(max(0, info.st_size - MAX_LOG_TAIL))
        tail = stream.read(MAX_LOG_TAIL)
    text = tail.decode("utf-8", errors="replace")
    if info.st_size > MAX_LOG_TAIL:
        text = text.partition("\n")[2]
    counts = {key: 0 for key in MARKERS}
    related = 0
    for line in text.splitlines():
        if not MOD_PATTERN.search(line) and not ADAPTER_PATTERN.search(line):
            continue
        related += 1
        lower = line.lower()
        for key, phrases in MARKERS.items():
            if any(phrase in lower for phrase in phrases):
                counts[key] += 1
    return {"bytes_read": len(tail), "tail_only": info.st_size > MAX_LOG_TAIL,
            "mod_related_lines": related, "known_message_counts": counts}


def collect(folder, log=None):
    if folder.is_symlink() or not folder.is_dir():
        raise ValueError("Select the existing mod-owned directory")
    result = {"manifest": manifest_report(folder), "dll_sha256": None,
              "dll_bytes": None, "log": None}
    dll = folder / "LardsSpeedo.dll"
    if dll.exists() or dll.is_symlink():
        info = checked_file(dll, MAX_DLL)
        with dll.open("rb") as stream:
            result["dll_sha256"] = hashlib.file_digest(stream, "sha256").hexdigest()
        result["dll_bytes"] = info.st_size
    if log is not None:
        result["log"] = log_report(log)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mod_directory", type=Path)
    parser.add_argument("--log", type=Path, help="Optional exact existing loader log")
    args = parser.parse_args()
    try:
        report = collect(args.mod_directory, args.log)
    except (OSError, ValueError) as error:
        # Do not print exception strings that may contain personal paths.
        parser.exit(2, f"Collection failed ({type(error).__name__}); check selected files.\n")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
