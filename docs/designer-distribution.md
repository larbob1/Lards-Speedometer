# Designer distribution checklist

The designer uses dynamically linked Qt 6 Widgets. The mod itself does not depend on Qt.

Linux packages use system Qt libraries. Windows staged runtime bundles remain CI-only until distribution review is complete. An executable-only experimental artifact passed CI at run 48847664951, requiring the user to supply matching Qt and VC++ runtimes separately. That historical artifact includes the former MIT license and build provenance, but does not establish compliance for any future Qt bundle. Staged Windows offscreen and native startup passed run 48847002517; executable-only artifact packaging passed on both platforms at run 48847664951. No self-contained Windows bundle has been distributed. Historical experimental artifact references (may be expired; not current download offers): [Windows executable only](https://github.com/larbob1/Lards-Speedometer/actions/runs/48854573777/artifacts/16558859323) and [Linux executable](https://github.com/larbob1/Lards-Speedometer/actions/runs/48854573777/artifacts/16558229584).

Before distributing any bundled Qt binaries:
- Inventory exact Qt modules, plugins and third-party binaries, and their respective licenses; remove unnecessary modules and plugins.
- Provide the applicable license texts, notices, matching corresponding source and any required build/relink information for distributed dependencies.
- Preserve users' ability to replace or modify the Qt libraries and debug such modifications. Verify applicable terms for every redistributed component.
- Check the Visual C++ runtime separately; prefer the official redistributable rather than bundling unreviewed binaries.
- Confirm isolated startup and package contents on the final archive. No stable release until the outstanding checks pass.

## Evidence and reduced-runtime review

Run 48854129677 passed Windows/Linux archive extraction and integrity checks. Its Windows audit inventoried 20 staged files: the application, Qt Core/Gui/Widgets/Network/Svg libraries, platform and optional plugins, and additional graphics runtime binaries. The inventory is metadata only:
https://github.com/larbob1/Lards-Speedometer/actions/runs/48854129677/artifacts/16560136294

Run 48854573777 tests a six-file candidate: our executable, Qt6Core.dll, Qt6Gui.dll, Qt6Widgets.dll, platforms/qwindows.dll, and platforms/qoffscreen.dll. The offscreen plugin is for testing. No runtime DLLs are uploaded. Both native and offscreen startup tests passed. The extracted executable-only Windows archive and Linux archive also passed. [Metadata inventory](https://github.com/larbob1/Lards-Speedometer/actions/runs/48854573777/artifacts/16557799792). The test-only offscreen plugin can be omitted from a future native Windows package only after separate validation. Run 48855480535 additionally passed the expanded editor smoke tests on Windows and Linux, including the minimal Windows runtime: layer creation/reordering/editing, invalid geometry rejection, undo/redo, all templates, preview units/range, real temporary-file export/import and invalid input rejection. Native file-picker dialogs and mouse dragging still require manual validation. This is not evidence of redistribution compliance. Updated metadata inventory: https://github.com/larbob1/Lards-Speedometer/actions/runs/48855480535/artifacts/16561020279 .

For a bundled candidate, use the exact Qt 6.8.3 source and component metadata corresponding to the installed binaries. The online Qt 6.8 documentation currently describes a later patch release and is not an exact 6.8.3 dependency manifest. Qt's SPDX SBOM documentation is a useful starting point, but the actual distributed files and their license texts must be reconciled. Include required notices, matching corresponding source availability and instructions for library replacement. Review any non-Qt files separately. Keep the self-contained bundle unpublished until this is done.

References:
- https://doc.qt.io/qt-6.8/licenses-used-in-qt.html
- https://www.qt.io/development/open-source-lgpl-obligations
- https://doc.qt.io/qt-6.8/licensing.html
- https://doc.qt.io/qt-6.8/windows-deployment.html

This is an engineering checklist, not a determination of legal compliance.

## GPLv3 transition

New project versions are GPL-3.0-only. Retain the former MIT notice, exact corresponding project source and dependency notices. Until the required dependency and source review is complete, native CI builds and validates archives locally but does not upload new binary packages. Earlier MIT artifacts are unaffected.
