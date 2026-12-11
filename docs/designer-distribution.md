# Designer distribution checklist

The designer uses dynamically linked Qt 6 Widgets. The mod itself does not depend on Qt.

Linux packages use system Qt libraries. Windows staged runtime bundles remain CI-only until distribution review is complete. An executable-only experimental artifact passed CI at run 48847664951, requiring the user to supply matching Qt and VC++ runtimes separately. It includes our MIT license and build provenance, but does not establish compliance for any future Qt bundle. Staged Windows offscreen and native startup passed run 48847002517; executable-only artifact packaging passed on both platforms at run 48847664951. No self-contained Windows bundle has been distributed.

Before distributing any bundled Qt binaries:
- Inventory exact Qt modules, plugins and third-party binaries, and their respective licenses; remove unnecessary modules and plugins.
- Provide the applicable license texts, notices, matching corresponding source and any required build/relink information for distributed dependencies.
- Preserve users' ability to replace or modify the Qt libraries and debug such modifications. Verify applicable terms for every redistributed component.
- Check the Visual C++ runtime separately; prefer the official redistributable rather than bundling unreviewed binaries.
- Confirm isolated startup and package contents on the final archive. No stable release until the outstanding checks pass.

References:
- https://www.qt.io/development/open-source-lgpl-obligations
- https://doc.qt.io/qt-6.8/licensing.html
- https://doc.qt.io/qt-6.8/windows-deployment.html

This is an engineering checklist, not a determination of legal compliance.
