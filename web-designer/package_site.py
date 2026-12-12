"""Assemble a production-shaped site without publishing any binary."""
import argparse
import hashlib
import html
import re
import shutil
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument("build", type=Path)
parser.add_argument("site", type=Path)
parser.add_argument("commit")
args = parser.parse_args()
if not re.fullmatch(r"[0-9a-f]{40}", args.commit):
    raise SystemExit("Expected exact source SHA")
if args.site.exists():
    raise SystemExit("Destination must be new")
args.site.mkdir(parents=True)
required = ("speedo_designer.js", "speedo_designer.wasm", "qtloader.js")
optional = ("qtlogo.svg", "speedo_designer.data")
for name in required + optional:
    source = args.build / name
    if name in optional and not source.exists():
        continue
    if source.is_symlink() or not source.is_file() or not source.stat().st_size:
        raise SystemExit(f"Invalid generated asset: {name}")
    shutil.copyfile(source, args.site / name)
    if name.endswith((".js", ".wasm")) and b"speedo_test_command" in source.read_bytes():
        raise SystemExit("CI test instrumentation present")
shell = args.build / "speedo_designer.html"
if not shell.is_file() or shell.is_symlink():
    raise SystemExit("Generated Qt shell missing")
page = shell.read_text(encoding="utf-8")
page, count = re.subn(r"<title>.*?</title>", "<title>Lard's Speedo Designer</title>", page, count=1, flags=re.I | re.S)
if count != 1:
    raise SystemExit("Unexpected Qt HTML template")
if "qtloader.js" not in page or "speedo_designer.js" not in page:
    raise SystemExit("Expected loader references absent")
if not re.search(r"</head\s*>", page, flags=re.I):
    raise SystemExit("Missing HTML head")
page = re.sub(r"</head\s*>", '<meta name="description" content="Create custom speedometers in your browser.">\n</head>', page, count=1, flags=re.I)
# Keep the editor as the landing page. The small source link is outside
# the Qt widget tree and remains usable during application startup.
source_link = '<a href="source.html" id="speedo-source-link" style="position:fixed;top:4px;right:8px;z-index:9999;background:#fff;color:#222;padding:4px 8px;font:12px system-ui;border:1px solid #888;border-radius:4px" target="_blank" rel="noopener">Source &amp; licenses</a>'
page, count = re.subn(r"</body\s*>", lambda match: source_link + "\n" + match.group(0), page, count=1, flags=re.I)
if count != 1:
    raise SystemExit("Missing HTML body")
(args.site / "index.html").write_text(page, encoding="utf-8")
commit = html.escape(args.commit)
(args.site / "source.html").write_text(f"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Source and licenses | Lard's Speedo Designer</title>
<style>body{{font:16px/1.6 system-ui,sans-serif;max-width:740px;margin:3rem auto;padding:0 1rem}}a{{overflow-wrap:anywhere}}code{{overflow-wrap:anywhere}}</style></head>
<body><p><a href="./">Return to designer</a></p><h1>Source and licenses</h1>
<p>Lard's Speedo Designer is free and open-source software under GNU GPL version 3 only.</p>
<p><a href="PROJECT-LICENSE.txt">GPLv3 license</a> · <a href="NOTICE.md">Project notices</a> · <a href="LICENSE-MIT-legacy.txt">Historical MIT notice</a></p>
<h2>Project source</h2><p>Build commit: <code>{commit}</code></p>
<p><a href="https://github.com/larbob1/Lards-Speedometer/archive/{commit}.tar.gz">Download project source</a> · <a href="https://github.com/larbob1/Lards-Speedometer/blob/{commit}/web-designer/DEVELOPMENT.md">Build instructions</a></p>
<h2>Dependency source candidates</h2><p>Qt 6.12.1, Emscripten 5.0.5, single-threaded.</p>
<ul><li><a href="https://download.qt.io/official_releases/qt/6.12/6.12.1/submodules/qtbase-everywhere-src-6.12.1.tar.xz">Qt Base 6.12.1</a></li>
<li><a href="https://download.qt.io/official_releases/qt/6.12/6.12.1/submodules/qtsvg-everywhere-src-6.12.1.tar.xz">Qt SVG 6.12.1</a></li>
<li><a href="https://github.com/emscripten-core/emscripten/tree/5.0.5">Emscripten 5.0.5 source</a></li>
<li><a href="https://github.com/emscripten-core/emsdk/tree/5.0.5">Emscripten SDK build tool</a></li></ul>
<p>This staging page is not a completed corresponding-source offer. Exact dependency correspondence, notices and release approval remain required before public distribution.</p>
<p><a href="SHA256SUMS.txt">Build checksums</a></p></body></html>
""", encoding="utf-8")
(args.site / ".nojekyll").touch()
(args.site / "BUILD.txt").write_text(f"Source: {args.commit}\nQt 6.12.1 / Emscripten 5.0.5 / single-threaded\n", encoding="utf-8")
shutil.copyfile("LICENSE", args.site / "PROJECT-LICENSE.txt")
shutil.copyfile("LICENSE-MIT-legacy.txt", args.site / "LICENSE-MIT-legacy.txt")
shutil.copyfile("NOTICE.md", args.site / "NOTICE.md")
(args.site / "PROJECT-SOURCE.txt").write_text(f"License: GPL-3.0-only\nExact project source: https://github.com/larbob1/Lards-Speedometer/tree/{args.commit}\nProject archive: https://github.com/larbob1/Lards-Speedometer/archive/{args.commit}.tar.gz\nDependency corresponding source review remains required before deployment.\n", encoding="utf-8")
# The full distribution license bundle is intentionally not generated by this
# script. The release workflow must gate on review and exact source access.
files = sorted(p for p in args.site.iterdir() if p.is_file())
(args.site / "SHA256SUMS.txt").write_text("".join(f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n" for p in files), encoding="ascii")
print(f"Staged {len(files)} files; distribution review still required")
