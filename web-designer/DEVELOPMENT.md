# Browser designer: Qt WebAssembly port

Status: Qt 6.12.1 evaluation passed compilation, upstream source checksum and Chromium/Firefox startup at commit d74302fd3a4a0b8e938274337576c82a6bc1d67b, run 48939583617. The browser CI baseline is now upgraded; full interaction validation and distribution review remain open. No deployment.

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
- [ ] Browser import size preflight, cancellation, export and reimport; compare canonical files to runtime parser.
- [ ] Exercise all layer types and templates, preview at both units, history and reorder, color picker, invalid input, unsaved-change handling and keyboard controls.
- [ ] Verify standard browser tab closure warning and browser download behavior; document limitations.
- [ ] Review exact Qt static-link distribution obligations (including matching corresponding source, notices and user relinking/rebuild requirements as applicable), dependency inventory and licenses. No public WASM artifact until reviewed.
- [ ] Promote a validated static site with index.html at its root as speedo-web-designer-site, in a successful Dev push workflow named Web designer checks.
- [ ] Manually dispatch the existing gated Pages workflow on main with the reviewed Dev SHA and CI run ID. Verify deployed URL before linking from public README.

The intended address is https://larbob1.github.io/Lards-Speedometer/. The experimental mod release remains independent of this milestone.

## Interaction CI

A separate instrumented WASM build exercises Qt widget signals and real browser file-selection/download events in Chromium and Firefox. The production build is never compiled with SPEEDO_WEB_TEST. These tests do not replace manual mouse-drag, layout, keyboard and accessibility review. Public distribution remains gated on Qt license/source review.

## Production staging

The package_site.py script creates a branded index.html from the Qt-generated shell, preserves the tested loader, includes only expected assets, excludes the test driver, and records provenance and SHA-256 sums. Browser startup tests run against this staged site. This is not authorization to redistribute the Qt-linked binary. The CI review artifact contains metadata, not executable web assets.

See [DISTRIBUTION.md](DISTRIBUTION.md) for the release review.
