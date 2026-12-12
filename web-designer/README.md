# Browser designer: release preparation

Status: planned; no browser implementation or public Pages deployment exists yet.

## Product scope

The web designer is an independent, static, client-side application. It imports, edits, previews and downloads version 1 .speedo files. It never requires game files, ModSDK, Qt installation, user accounts, a database or server-side processing. The native designer remains supported separately. No runtime mod changes are required to deliver the web designer.

## Proposed implementation

- TypeScript UI, HTML Canvas preview, keyboard-accessible inspector and layer list.
- Shared C++ core compiled with Emscripten to WebAssembly for theme validation, canonical import/export, speed conversion and draw-command generation. Use the existing headers rather than a second parser or independent speed math.
- Browser-only file import/download, bounded input reads, explicit unsaved changes confirmation and an undo/redo model. Do not write to game files or access unrelated files.
- Support all nine existing layer types, all four built-in templates, MPH/km/h, speed simulation, gauge range, position, color, opacity and layer order within the existing v1 format. Keep the format limits and portable filename rules.
- Use relative asset URLs so deployment under /Lards-Speedometer/ works. No external CDN dependency, telemetry, remote theme execution, or inline user-provided HTML.
- Keep the browser build separate from the existing desktop and DLL CMake targets. Pin toolchain and package lockfile before release.

## CI and Pages contract

Development lives on Dev under web-designer/. Keep main as the public distribution branch.

Create .github/workflows/web-designer.yml on Dev once an executable implementation exists. On Dev pushes, build with pinned dependencies, run native/shared-core and WASM parity tests, browser tests and static build checks. Upload only the tested static site as an Actions artifact named speedo-web-designer-site, with index.html at its root. Set the workflow display name to Web designer checks. Do not deploy automatically from Dev.

The public main branch has a manually dispatched Pages preparation/deployment workflow. It must accept an exact reviewed Dev commit and passing CI run ID, verify the run identity, download the static artifact, and publish only that artifact to GitHub Pages. Pages configuration is an owner action; use Settings > Pages > Build and deployment > Source > GitHub Actions. The intended address is https://larbob1.github.io/Lards-Speedometer/ (not live until successfully deployed).

## Required release gates

- [ ] Build and test actual browser editor; no placeholder or mock designer promoted.
- [ ] Native/wasm round trips for every layer and template; compare runtime draw commands across units and representative speed values.
- [ ] Verify invalid input, 8 KiB limit, 32-layer limit, portable filenames and version rejection.
- [ ] Browser tests: import, edit, reorder, undo/redo, live preview, download, reopen; keyboard use and unsaved edits.
- [ ] Test Chromium and Firefox; document any other browser limitations.
- [ ] Verify relative paths, WASM loading, no external requests during editing, and clean deployment artifact.
- [ ] Manual visual comparison against runtime backend; document font/antialiasing differences.
- [ ] Review licenses, dependency inventory and asset provenance.
- [ ] Approve the exact source SHA and successful run before deployment.
- [ ] Smoke test the deployed URL and downloaded .speedo file before adding a live designer link to the public README.

The mod's experimental release is independent of the browser designer milestone.
