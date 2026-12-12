# Web designer distribution review

Status: OPEN. Do not publish a WASM binary until the review is complete.

## Approved project license

Qt for WebAssembly is statically linked in this build. Qt identifies GPLv3 as an open-source licensing option for WebAssembly. The owner approved GPL-3.0-only for new versions of the entire project, including the mod, desktop designer and web designer. Previously distributed MIT copies retain their original rights. Third-party components retain their respective terms. Confirm actual linked modules, applicable rights and corresponding source before distributing any new combined browser binary.

## Exact release evidence

- Current browser CI baseline: Qt 6.12.1 wasm_singlethread, Emscripten 5.0.5. The previous 6.8.3/3.1.56 baseline is historical.
- Review the actual link command, Qt build configuration, exact linked archives and transitive third-party code. Available archives are not proof of linkage.
- Inspect the matching Qt SPDX SBOM, source attribution files and license texts, and the relevant Emscripten runtime notices.
- Verify the exact Qt source package and any vendor patches against the installed binaries. Candidate upstream source: https://download.qt.io/official_releases/qt/6.12/6.12.1/submodules/ (select the actual linked modules).
- Preserve original copyright and license notices, Qt loader notices, and relevant bundled font and third-party notices.
- Provide complete corresponding source for the combined browser release, including the exact project commit, matching Qt sources, any changes, build configuration and build scripts. Make source available to recipients at no charge with clear directions adjacent to the binary, and retain access for as long as required. Verify reproducible rebuild instructions.
- Include GPLv3 full text and applicable third-party notices in the deployed distribution after review.
- Review Qt 6.12.1 and Emscripten security advisories for relevant browser build components before public distribution; record mitigation or upgrade.
- Document any remaining obligations, record the approved GPLv3 policy and complete the corresponding-source review, and only then enable the public site artifact.

## References

- https://wiki.qt.io/Qt_for_WebAssembly
- https://doc.qt.io/qt-6.8/licensing.html
- https://doc.qt.io/qt-6.8/licenses-used-in-qt.html
- https://www.qt.io/development/open-source-lgpl-obligations
- https://www.gnu.org/licenses/gpl-3.0.html
- https://wiki.qt.io/SBOM

This is a technical compliance checklist, not legal advice or a completed compliance determination.

## Qt Base source provenance (historical baseline)

Official Qt archive: https://download.qt.io/archive/qt/6.8/6.8.3/submodules/qtbase-everywhere-src-6.8.3.tar.xz
Official checksum metadata: https://download.qt.io/archive/qt/6.8/6.8.3/submodules/qtbase-everywhere-src-6.8.3.tar.xz.mirrorlist
SHA-256: 56001b905601bb9023d399f3ba780d7fa940f3e4861e496a7c490331f49e0b80

A separate CI job downloads and verifies this candidate upstream source archive and records attribution file paths. The result does not yet prove that the installed Qt kit was built from exactly these sources, that Qt Base is the only source dependency, or that all notices are included. The source archive will need durable distribution alongside the final binary, not only an expiring CI artifact.

Security review: consult the current https://www.qt.io/security-advisories list. Qt 6.8.3 predates later Qt Base fixes, including CVE-2025-5455 (data URL handling) and CVE-2026-131915 (XML reader); applicability to the actual browser target is not yet established. The editor imports bounded plain-text .speedo records, not user-supplied SVG/XML/URLs. This narrows direct application input but does not constitute a complete Qt attack-surface review. Assess linked features, and select an appropriate maintained or patched Qt build before publication if needed. Do not equate passing tests with security clearance.

## Verified source evidence and browser regression

Qt Base source archive checksum passed in run 48939239171, artifact 16601677172. This verifies upstream source identity only. In run 48938856444, the instrumented Chromium test progressed through editing, history, reordering, unit switching and invalid filename rejection, then timed out awaiting a real download. The browser download path now uses an immediate Blob/object URL and anchor download with the validated filename and exact serialized bytes, instead of relying on the Qt file save wrapper. The same download assertion remains mandatory. Firefox interaction has not yet been verified. The public site remains blocked pending full interaction and dependency review.

## Updated browser baseline

Run 48939583617 passed the Qt 6.12.1 and Emscripten 5.0.5 evaluation, including Qt Base source verification and browser startup in both Chromium and Firefox. The primary browser CI now uses those versions. Native desktop CI and the published mod remain unchanged. This is not a completed security or license audit.

Qt Base candidate source: https://download.qt.io/official_releases/qt/6.12/6.12.1/submodules/qtbase-everywhere-src-6.12.1.tar.xz
SHA-256: cd837bb9fd631e20439a04eaa0c2f252f19ad92fdf5adf10229d0fbc2fab2d53

CI records archive references in generated build commands as review evidence. Archive references alone do not identify all linked members, generated code, or runtime assets. Inspect exact notices and source correspondence before authorizing distribution. Owner approval of the project license transition is recorded. Do not enable public binary upload before dependency, notices and corresponding-source review is complete.

## GPLv3 validation and source inventory

At b9af65cfb101d84d5c52de04fc6ee1452eedf1a1, run 48939972617 passed the interaction suite in both engines. After the GPL transition, run 48940564532 passed production startup and Chromium interaction, but Firefox timed out waiting for the oversized-file import rejection. The correction processes both input and change events once and avoids cancelling a read in progress. Tests now exercise actual temporary files. The intermittent failure remains open until the corrected candidate passes.

The generated link command references Qt Core, Gui, Widgets, OpenGL, SVG, qwasm, qsvgicon, qgif, qico, qjpeg, qsvg and bundled FreeType, HarfBuzz, libjpeg, libpng, PCRE2 and zlib. These are archive references rather than proof of every linked object. Qt SVG source is therefore included in the source provenance gate in addition to Qt Base. The official Qt SVG 6.12.1 archive is https://download.qt.io/official_releases/qt/6.12/6.12.1/submodules/qtsvg-everywhere-src-6.12.1.tar.xz (SHA-256 6a7157a9a0556a129ae6582c7fbe57a0d6c0b83083cfcbd38d5d4a93b30c46e1). Qt and Emscripten notices, complete corresponding source availability and exact binary correspondence remain open. No public binary upload is authorized.

## Latest verified candidate and notice staging

Run 48941370344 passed the corrected browser tests in both engines, including oversized and invalid imports and real export/import round trips. Run 48941370326 verified both Qt source archive checksums. The staged site now includes a separate source and licenses page with exact project SHA and candidate dependency source links. A metadata-only CI artifact collects original Qt source license and attribution files with an indexed hash manifest and records Emscripten release and notice metadata. These are inputs to review, not a complete distribution offer. Do not deploy the staging page or binary until the source offer and dependency notices are reconciled, including bundled fonts and generated runtime components, and validated against the selected binary.

## Notice artifact inspection

Run 48941983104 produced 290 indexed notice files (artifact 16603066858). All 290 stored notice digests were independently verified. Inspection identified missing attribution-referenced files for FreeType BDF/PCF/zlib portions, IJG JPEG and the DejaVu fonts in Qt WASM, as well as notices in other Qt source directories. Qt source attribution metadata lists FreeType 2.15.0, HarfBuzz 15.1.0, libjpeg-turbo 3.2.1, libpng 1.6.59, PCRE2 10.49, zlib 1.4 and DejaVu 2.37. The revised collector resolves declared LicenseFile and LicenseFiles references, records unresolved metadata, verifies the required linked-component notice paths and excludes actual font and binary files. Review the new artifact and exact Emscripten runtime correspondence before distribution. No public binary has been uploaded.

## Candidate notice bundle integration

Run 48942219302 collected 301 source notices, resolved all 51 declared references and reported zero parse issues. Independent inspection of artifact 16603067321 verified every indexed notice digest. Artifact 16603191963 records the installed Qt build SBOM source revisions (Qt Base 5af1a37e31a869cd6eb8a73d82e2c71a450e6634 and Qt SVG ce2d9787bf7c6e4d9ab79b33b99ebbcfec7aef00), emcc bc569045b14c3fa7b960734ed2c50da7b20adea4, emsdk c9ef2c9d6000341d667a32a807ba47ca489d1e1b and SDK release bundle 6eae703422b3962d1ed75e15f728ece57aad6bd6. The new staging step checks these identities against each candidate, verifies both Qt source archives and every notice digest, copies Qt and selected Emscripten runtime license text into a browsable license directory, and regenerates the entire site manifest. No executable or font file is copied by the notice collector. Full corresponding-source review, exact vendor source/configuration reconciliation and manual usability checks remain required; the candidate site is not uploaded or deployed. The new staging step must pass CI before further promotion.

## Browser test-driver reliability

Run 48942219301 passed production startup and Chromium interaction but Firefox timed out awaiting invalid filename rejection before the real download test. Its last status remained Design updated, with no reported page errors. This does not isolate a product defect versus a missed test command. The instrumented driver now invokes non-file Qt signals directly and uses dedicated real-click buttons for file import and export, with per-command acknowledgement. The production binary is unchanged by the driver changes. The complete test suite remains a mandatory release gate, and a test-driver pass does not replace real editor mouse and keyboard validation.

## Integrated packaging and browser follow-up

Run 48942607955 passed the integrated source and license staging and both browser interaction tests. Run 48942861983 independently passed staging (301 Qt and nine Emscripten notice files) and Chromium but repeated the intermittent Firefox invalid-filename status failure. A test-only command now exercises the same export method for rejection, with synchronous snapshot publication after every command and direct references to the actual Import/Export buttons for genuine file gestures. Successful export still requires a trusted browser click and a real download event. No production filename checks or test assertions have been removed. The corrected harness must pass CI; the full source correspondence and manual usability gates remain open.

## Source-built Qt candidate

The vendor kit's SBOM records upstream revisions and the source archives have verified digests. To reduce uncertainty about build configuration and patches, a separate evaluation now builds Qt Base and SVG directly from those checked archives using the pinned Emscripten toolchain, then builds the designer using the new target kit. The checked-in rebuild_qt.sh records configuration and build logs; the workflow rejects explicit references to prebuilt target Qt libraries and smoke-tests the result. Matching host tools are still obtained from the official kit. This is an unvalidated alternative candidate, not a byte-for-byte recreation of the existing vendor binary or authorization to distribute. If the evaluation passes, complete the interaction suite and reconcile the notices and source offer against the new build before choosing the release baseline. Reference: https://doc.qt.io/qt-6.12/wasm.html and https://doc.qt.io/qt-6/configure-options.html .

## Scoped browser dependency security review (2026-12-12)

The pinned browser candidate uses Qt 6.12.1 source archives and Emscripten 5.0.5. Checked the [Qt security advisory index](https://www.qt.io/security-advisories) on 2026-12-12 against the actual reviewed archive references (Qt Core, Gui, Widgets, OpenGL, SVG, platform/image plugins and bundled libraries).

| Advisory | Assessment for the pinned candidate |
| --- | --- |
| CVE-2026-131915 (QXmlStreamReader) | Publisher identifies 6.12.1 as fixed. |
| CVE-2026-95611 (SVG filter) | Publisher identifies 6.12.1 as fixed. |
| CVE-2026-105924 (CBOR conversion) | Publisher identifies 6.12.1 as fixed. |
| CVE-2026-107157 (CBOR parsing) | Publisher identifies 6.12.0 as fixed; candidate is newer. |
| CVE-2026-8168 (SVG parser/renderer) | Publisher identifies 6.12.0 as fixed; candidate is newer. |
| CVE-2026-118968 (WAV decoding) | Publisher identifies 6.12.1 as fixed; Qt Multimedia is not in the reviewed archive references. |
| CVE-2026-116337 (HTTP response handling) | Publisher identifies 6.12.1 as fixed. Qt Network is not in the reviewed archive references. |

The [Qt 6.12.1 release announcement](https://www.qt.io/blog/qt-6.12.1-released) confirms this is a maintenance release. The designer directly accepts bounded plain-text speedometer files, not arbitrary SVG, XML, audio or CBOR input. This narrows the direct input surface, not the entire runtime's attack surface. The archive review is not a full vulnerability scan: transitive bundled libraries, Emscripten runtime components and the actual user's browser still need consideration. Do not use this screening as an unconditional security clearance.

Source-built notice reconciliation completed successfully in run [49014589964](https://github.com/larbob1/Lards-Speedometer/actions/runs/49014589964) at the time of inspection; its interaction step was still running. The new source-built workflow at 00b409c includes production site verification and the Firefox correction; that full candidate run must pass before promotion. No public artifact is authorized by this review.

## Corresponding-source scope decision (2026-12-12)

For the source-built browser candidate at 8ef739967522450e6bd7efdcd5672f046076701a, distinguish build tools from runtime code. [GPLv3 sections 1 and 6](https://www.gnu.org/licenses/gpl-3.0.html) exclude qualifying unmodified general-purpose tools from Corresponding Source, but require source for the covered work and its build/control scripts. The engineering baseline is therefore to use the pinned, available unmodified compiler and Qt host tools, document their versions and installation, and reconcile code incorporated into the distributed output. Rebuilding an entire unmodified compiler is not an independent release milestone. This is a scoped interpretation, not legal clearance; any modified or incorporated toolchain components require separate review.

The production link command in evidence artifact 16640600052 explicitly references 17 Qt archives, generated Qt plugin/resource objects (including WASM fonts), Emscripten embind and fetch support. It does not enumerate the compiler driver's implicitly selected runtime objects. The retained Emscripten tree and staged notices are useful evidence, but do not alone establish complete coverage of those implicit runtime components. Next distribution review: identify implicit runtime sources and applicable notices, reconcile the generated resources with Qt source, and document a durable source location alongside any eventual approved binary. Do not add an LLVM compiler rebuild requirement solely because em++ was used. Retain the current binary distribution hold and GPL-3.0-only project license. The mod's separate host-linking question remains unresolved.
