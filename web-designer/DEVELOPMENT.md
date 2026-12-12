# Browser designer: Qt WebAssembly port

Status: GPLv3 build at 9b6c64426ba6aa9f17c38262e25ba2c295992406 passed production startup, browser editor interaction and file round-trip checks in both Chromium and Firefox (run 48941370344). Qt Base and Qt SVG source archive checksums passed (run 48941370326). Additional usability checks and distribution review remain open. No deployment.

## Design

Build the existing designer/main.cpp with Qt 6.12.1 and Emscripten 5.0.5, single-threaded. Reuse the exact editor model, templates, renderer, parser, serializer, undo/redo and layer controls. The mod and native designer remain separate build targets. No new theme format, JS parser, backend service, accounts or game access.

Browser-specific adaptations: asynchronous file import and download, filename validation, nonblocking color and discard dialogs. A browser file input checks the 8 KiB limit before reading selected bytes; a fixed-size WASM buffer and the shared parser enforce the limit again. A beforeunload listener requests the browser's standard warning for unsaved work, subject to browser policy. The Blob/object URL export path requests a download but cannot confirm it completed; the UI does not mark it saved. All of these behaviors require browser verification.

## Build

Use matching host Qt 6.12.1 and wasm_singlethread Qt 6.12.1 with Emscripten 5.0.5 activated. Configure with the WASM Qt kit's explicit CMake toolchain:

    cmake -S . -B build-wasm -G Ninja -DCMAKE_TOOLCHAIN_FILE="$QT_ROOT_DIR/lib/cmake/Qt6/qt.toolchain.cmake" -DQT_HOST_PATH="$QT_HOST_PATH" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DSPEEDO_BUILD_DESIGNER=ON -DSPEEDO_BUILD_MOD=OFF
    cmake --build build-wasm --target speedo_designer

Serve generated HTML/JS/WASM via a local HTTP server, not file://. The compile-only CI workflow intentionally does not upload or deploy the binary until redistribution review and browser validation. Single-threaded avoids requiring cross-origin isolation headers.

## Release gates

- [x] WASM compilation succeeds and generated loader files are complete.
- [x] Native designer tests passed on Windows and Linux at commit 0ce69762c134aebc6ed26642f4c1ed3785f9f961, run 48918866762.
- [x] Browser launch in Chromium and Firefox under repository subpath.
- [x] Browser import size preflight, invalid file rejection, export and reimport of canonical files in Chromium and Firefox.
- [ ] Exercise native browser file-picker cancellation and reopen.
- [ ] Exercise all layer types and templates, preview at both units, history and reorder, color picker, invalid input, unsaved-change handling and keyboard controls.
- [ ] Verify standard browser tab closure warning and browser download behavior; document limitations.
- [ ] Review exact Qt static-link distribution obligations (including matching corresponding source, notices and user relinking/rebuild requirements as applicable), dependency inventory and licenses. No public WASM artifact until reviewed.
- [ ] Reconcile main's obsolete workflow-name requirement with the reviewed source-built workflow and its eventual approved site artifact. Do not rename or substitute a metadata-only artifact to bypass this gate.
- [ ] Manually dispatch the existing gated Pages workflow on main with the reviewed Dev SHA and CI run ID. Verify deployed URL before linking from public README.

The intended address is https://larbob1.github.io/Lards-Speedometer/. The experimental mod release remains independent of this milestone.

## Interaction CI

A separate instrumented WASM build exercises Qt widget signals and real browser file-selection/download events in Chromium and Firefox. The production build is never compiled with SPEEDO_WEB_TEST. These tests do not replace manual mouse-drag, layout, keyboard and accessibility review. Public distribution remains gated on Qt license/source review.

## Production staging

The package_site.py script creates a branded index.html from the Qt-generated shell, preserves the tested loader, includes only expected assets, excludes the test driver, and records provenance and SHA-256 sums. Browser startup tests run against this staged site. This is not authorization to redistribute the Qt-linked binary. The CI review artifact contains metadata, not executable web assets.

See [DISTRIBUTION.md](DISTRIBUTION.md) for the release review.

## Integrated candidate

Run 48942607955 passed the full browser suite and integrated notice staging. Run 48942861983 passed the integrated package again but had an intermittent Firefox invalid-filename status failure. Test-only synchronous state capture and an explicit rejection check are under validation. Production code paths remain unchanged. Release is still gated.

## Production acceptance handoff

The source-built run 49017484682 passed the complete automated interaction suite and verified a 335-file staged site. The production WASM target is separate from the instrumented target, which must never be published. The source-built job currently retains evidence only. For manual acceptance, use a locally built production site (SPEEDO_WEB_TEST=OFF) from the exact reviewed revision; serve it through HTTP under /Lards-Speedometer/. Do not use the public Pages URL as evidence until deployment is verified.

Record the exact source SHA, browser/version, OS, viewport and result. Use normal mouse and keyboard interaction rather than the instrumented test driver. Check startup, scrolling at small/large viewport, all layer types and templates, preview units, drag and property editing, color picker, keyboard shortcuts, undo/redo, invalid filename rejection, actual file download, import/cancel/reopen, dirty-state warning and round trip. Verify the source/license links and note browser warning/download limitations. Do not mark a case passed solely because the corresponding instrumented test succeeded. Review complete corresponding source and applicable dependency terms before any public WASM upload.

## Staged replacement Pages deployment gate

Dev now contains a proposed replacement for the older main workflow. It is dispatch-only and its jobs require main. It checks a committed approval record (deployment-approval.json), the exact Dev SHA, successful push workflow identity, exact unexpired site artifact ID and ZIP SHA-256, and the approved full site manifest SHA-256. It runs the independent production site verifier before transferring an artifact to the Pages deployment job. The approval record is deliberately false with empty identities; no candidate has been approved. The source-built workflow continues to upload metadata only. Do not change the record or upload a production artifact before completing the distribution review and the required production acceptance. Main remains unchanged until a reviewed promotion reconciles the workflows. Never substitute qt-source-rebuild-evidence for the production site.

## Standalone source-built production recipe

The Qt source archives can be supplied locally rather than downloaded again. Use a clean Git checkout of the exact reviewed project commit, matching Qt 6.12.1 host tools, Ninja/CMake and the activated Emscripten 5.0.5 environment. Supply a new nonexistent work directory and install prefix. The optional fourth argument to rebuild_qt.sh is a directory containing the two exact upstream Qt source archives. Each is copied and checked against the same pinned SHA-256 before extraction; omitting the argument uses the existing HTTPS download path.

```sh
bash web-designer/rebuild_qt.sh /tmp/speedo-qt-work "$QT_HOST_PATH" /tmp/speedo-qt-install /path/to/verified-qt-archives
bash web-designer/rebuild_site.sh /tmp/speedo-qt-install "$QT_HOST_PATH" /tmp/speedo-web-build /tmp/speedo-site/Lards-Speedometer /tmp/speedo-qt-work
```

The second script uses the same production build configuration as CI, checks the Git revision and tracked changes, verifies the compiler identity, records linker commands and checks package checksums. CI now invokes the same script; the optional local archive path and new script integration await verification. This produces the preliminary site, not the final approved distribution. Complete notice staging and verification using the subsequent source-built workflow steps; do not publish preliminary assets. The installed Emscripten compiler and host tools are still external prerequisites.

## Source-only handoff

Successful source-built CI run 49020270507 at 27dd359 validated the shared production recipe, source-built notice reconciliation and both browser interaction suites. Its retained evidence artifact 16636897920 is metadata, not the production site. The source-built workflow now additionally retains a source-only artifact after the complete browser checks: exact project Git archive, the two checksum-verified Qt source archives, dependency revision references and a checksum manifest. This is an input handoff for review, not a complete or durable corresponding-source offer; the Emscripten runtime source and matching host tools still require separate reconciliation. The artifact expires after 14 days and contains no compiled designer. Do not use this artifact as a Pages deployment candidate. This new retention step awaits CI verification.

### Emscripten source preservation

Source-built run 49022400975 at 70810a172d852f3dd26ebe0ede515d698a2b6f9d passed. The retained artifact 16638423847 was independently opened and verified: outer SHA-256 d902de949ec5a5243ca57daf1e775ffe5322706b2f7fc52e9fe99d893a0a3dd5, all four manifest entries match, Git archive PAX commit matches, Qt archive hashes match the pinned inputs, and the project archive contains the license and both rebuild scripts. The next revision retains exact Git archives of Emscripten and emsdk and compares nine notice files and three JavaScript templates with installed toolchain copies. The pinned upstream Emscripten tree contains all twelve paths and identifies three test submodules excluded by git archive. These checks are scoped correspondence evidence, not proof of all linked runtime objects or a complete compiler reconstruction. The new retention and comparison steps await CI verification. The 14-day artifacts are not a permanent source offer.

### Reconstruct directly from the preserved project archive

Run 49026121561 completed successfully; artifact 16638754104 was independently checked against its published SHA-256 25737d8c9862c67193f063a96db9fcc3618d9399694970bd784d4756e956eabf. All seven manifest digests matched, as did the three Git archive commit headers and all twelve recorded Emscripten file hashes against the archived source. CI reports comparison with installed runtime copies; the independent archive check does not reproduce that comparison. The project archive does not include .git. The standalone build therefore now supports an archive mode (Python 3.12 or newer). From the exact reviewed source's scripts, pass the archive and a trusted externally verified SHA-256:

```sh
bash web-designer/rebuild_site.sh /tmp/speedo-qt-install "$QT_HOST_PATH" /tmp/speedo-web-build /tmp/speedo-site/Lards-Speedometer /tmp/speedo-qt-work --archive /path/to/PROJECT-SOURCE.tar.gz "$PROJECT_ARCHIVE_SHA256"
```

Set PROJECT_ARCHIVE_SHA256 to the reviewed digest before running the command; an untrusted accompanying manifest alone is not authentication. The helper checks the compressed bytes, validates the embedded Git archive revision and bounded regular-file paths, rejects symlinks and existing destinations, and extracts to a new sibling directory of the requested build path. CI now builds from the actual archive it retains, rather than a checkout. Archive mode and CI integration passed in the run documented below. Matching Qt host tools and Emscripten compiler are still required. Distribution remains unapproved.

### Verified archive-mode build (2026-12-12)

[Run 49027750569](https://github.com/larbob1/Lards-Speedometer/actions/runs/49027750569) passed at `8ef739967522450e6bd7efdcd5672f046076701a`, including Qt source rebuild, production compilation from the retained project archive and browser interaction checks. [Core checks](https://github.com/larbob1/Lards-Speedometer/actions/runs/49027750652) and [browser port checks](https://github.com/larbob1/Lards-Speedometer/actions/runs/49027750612) passed for the same revision.

- [Source input artifact](https://github.com/larbob1/Lards-Speedometer/actions/runs/49027750569/artifacts/16640435824): SHA-256 `bc8fbf8849065123d3497b8cf1e87ef96c7b2d51cfaa327033c303b047f11a02`.
- [Evidence artifact](https://github.com/larbob1/Lards-Speedometer/actions/runs/49027750569/artifacts/16640600052): SHA-256 `62db76967e84a3adb68aa43db65176aa605262f635486d53035036a659329718`.
- Independently checked both outer digests and ZIP CRCs, all seven source-bundle manifest digests and the embedded Git archive commit headers for the project, Emscripten and emsdk. For this exact source bundle, set `PROJECT_ARCHIVE_SHA256=dbd460ee66276fd4ed097537831eb3dff8f04d015106dcce6d9220c1660f16c8` in the archive-mode recipe above.

The source-only archive is retained for 14 days; it is not a durable complete corresponding-source offer. Production manual acceptance, linked-source distribution review and permanent hosting remain open. No production binary was published and no deployment is authorized. Do not repeat a source rebuild solely to refresh this evidence; rebuild when the candidate or its build inputs change.

### Corrected runtime-notice candidate (2026-12-12)

The source-built candidate `03e0a640e9bea61abdb8117fc6bbdad2f45ea58e` supersedes the archive-mode candidate above for browser evaluation. [Core checks](https://github.com/larbob1/Lards-Speedometer/actions/runs/49030935094), [browser port checks](https://github.com/larbob1/Lards-Speedometer/actions/runs/49030935180) and [full source rebuild](https://github.com/larbob1/Lards-Speedometer/actions/runs/49030935177) passed. The source build staged 301 Qt and ten Emscripten notices (now including musl COPYRIGHT), verified 336 site files and passed both browser interaction suites.

- [Source inputs](https://github.com/larbob1/Lards-Speedometer/actions/runs/49030935177/artifacts/16641183058): ZIP SHA-256 `287b5120faf8a9e23dbc2993ec09ef9a10dc06d336e829d9acf6ae2aece4993a`.
- [Build evidence](https://github.com/larbob1/Lards-Speedometer/actions/runs/49030935177/artifacts/16640454748): ZIP SHA-256 `f79525943588752e62c203b6f521e7c25f6eaf2db631f7436f53d2b903da25eb`.
- For this bundle use `PROJECT_ARCHIVE_SHA256=e67f2c74ca2faf2e5daeb22918ebdd6452e1b4b2f75c6d868a03a1116edd9dee` in the archive-mode command above. Do not reuse the older candidate's digest.

Independent archive inspection on 2026-12-12 checked both ZIP digests and CRCs, all seven source-bundle checksum entries, all thirteen recorded Emscripten file hashes against the archived source, and all ten staged Emscripten notices byte-for-byte against those archived files. BUILD-SOURCE.txt in this immutable artifact still says nine notices; the thirteen-entry comparison manifest and actual ten notice files are authoritative for this candidate. Correct the generated metadata wording in the next substantive source-workflow change rather than rerunning the full build solely for that sentence.

These expiring artifacts provide evidence and source inputs only, not permanent complete corresponding-source hosting or a production deployment artifact. No distribution approval or manual acceptance is implied. Keep the binary publication hold in place pending those gates.
