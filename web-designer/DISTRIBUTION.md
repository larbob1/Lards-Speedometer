# Web designer distribution review

Status: OPEN. Do not publish a WASM binary until the review is complete.

## Proposed license route

Qt for WebAssembly is statically linked in this build. Qt identifies GPLv3 as an open-source licensing option for WebAssembly. The proposed combined browser application distribution is GPLv3, with the existing MIT permissions on the project's own code retained. The mod DLL is independent and is not being relicensed. No license is changed by this document. Confirm the actual linked modules and license compatibility before adopting this route.

## Exact release evidence

- Qt 6.8.3 wasm_singlethread, Emscripten 3.1.56.
- Review the actual link command, Qt build configuration, exact linked archives and transitive third-party code. Available archives are not proof of linkage.
- Inspect the matching Qt SPDX SBOM, source attribution files and license texts, and the relevant Emscripten runtime notices.
- Verify the exact Qt source package and any vendor patches against the installed binaries. Candidate upstream source: https://download.qt.io/archive/qt/6.8/6.8.3/submodules/ (select the actual linked modules).
- Preserve original copyright and license notices, Qt loader notices, and relevant bundled font and third-party notices.
- Provide complete corresponding source for the combined browser release, including the exact project commit, matching Qt sources, any changes, build configuration and build scripts. Make source available to recipients at no charge with clear directions adjacent to the binary, and retain access for as long as required. Verify reproducible rebuild instructions.
- Include GPLv3 full text and applicable third-party notices in the deployed distribution after review.
- Review Qt 6.8.3 and Emscripten security advisories for relevant browser build components before public distribution; record mitigation or upgrade.
- Document any remaining obligations, confirm the distribution license with the owner, and only then enable the public site artifact.

## References

- https://wiki.qt.io/Qt_for_WebAssembly
- https://doc.qt.io/qt-6.8/licensing.html
- https://doc.qt.io/qt-6.8/licenses-used-in-qt.html
- https://www.qt.io/development/open-source-lgpl-obligations
- https://www.gnu.org/licenses/gpl-3.0.html
- https://wiki.qt.io/SBOM

This is a technical compliance checklist, not legal advice or a completed compliance determination.
