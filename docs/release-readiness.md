# Release readiness and local handoff

Status: experimental, feature frozen, no game validation yet. Do not promote main or publish a stable release simply because CI passes.

## Verified evidence

- Mod build c104a9653ca1f06513c84e3f2aa534e64faeaad8: [SDK adapter and package audit](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48855900136), [core checks](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48855900099).
- Subsequent UI recovery regression tests: [Windows/Linux core checks](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48856100368).
- Standalone designer: [Windows/Linux interactive smoke and package checks](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48855480535). Native file dialogs and actual mouse dragging are not covered.
- Synthetic render performance is documented in [integration notes](integration.md); it is not an in-game benchmark.
- Exact candidate links and hashes: [experimental validation](experimental-validation.md).
- Documentation-triggered rebuild at `8b12e7a0cf07fe50c2ee637a0a599b64c91d5eda`: [SDK/package audit](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48856327776), [core checks](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48856327623), both passed. [Mod ZIP](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48856327776/artifacts/16561560534); inner ZIP SHA-256 `5c57f5114672fe7231cbf04c89eefa76be4b7fe6c97d4e213050602b158489d4`; DLL SHA-256 `db455263ce8e00b5b74f72f150093569bd4ccbf36baf564a59d3f36229e5b4fc`. No runtime source change from the earlier candidate.
- Core checks also passed after the README update at run 48859215301. Public main contains installation documentation, not a stable code promotion.

## Release gates

| Gate | Evidence required | State |
| --- | --- | --- |
| Core and SDK CI | Passing jobs for candidate source and test changes | Verified for builds above |
| Host compatibility | Exact host/API/build and documented activation | Open |
| Basic telemetry | Correct display on foot, stopped and moving | Open |
| Controls | F4/F11, focus loss, menus, restart and capture release | Open |
| Themes and persistence | Four built-ins and independent custom import; restart and fallback | Open |
| Stability | No new crashes or stuck controls, normal host exit | Open |
| Performance | Paired baseline/enabled measurements, including uncertainty | Open |
| Designer | Manual native dialogs and drag validation | Open |
| Bundled Windows designer | Exact Qt component license/source review and final package validation | Open; optional for separate mod release |

The designer is not a runtime dependency. An executable-only Windows designer and a system-Qt Linux designer already exist. A bundled Windows designer is a separate distribution milestone, not a prerequisite for validating or releasing the mod itself.

## Local handoff

Use the [first local test report](local-test-report.md) for the exact candidate, checksums, preflight, functional checks and paired performance measurements.

1. With the game closed, identify host version, API, game build and documented mod directory/activation procedure from existing logs and documentation. Read-only first. Do not modify original game files or saves. Do not collect credentials or unrelated personal information.
2. Compare against the current manifest and runtime allowlist. LarpCity 1.3.1 alone is not proof of compatibility. If any requirement is unknown or does not match, report that and stop.
3. Once compatibility is established, verify the exact downloaded package against the named CI artifact and its checksums. Keep the package disabled until ready for a controlled offline story-mode test.
4. Follow the acceptance sequence in experimental-validation.md. Stop at the first safety/stability failure. Keep game saves and original game data untouched.
5. Return results per gate (pass/fail/not tested), exact artifact commit, host/API/build, OS/Proton/driver, symptoms and redacted relevant logs. Report performance separately.

Remote work should address concrete failing tests and identified defects. Keep Dev experimental until the release gates for the intended supported platform are satisfied. Do not advertise untested platforms as supported.


## 1.0 recovery baseline (2026-12-12)

This supersedes the older general status above; older builds remain historical evidence only. Dev `5c828d621cc3254396e644e0cd6bd1ea1b871b22` and main `f617c7ee9d31252876869df4d25802d22450964d` diverged (209 Dev-only commits, 12 main-only). Preserve public assets and both histories at promotion. No open issues or PRs at inspection. The only published release is v0.1.0-experimental.1 with LardsSpeedo-beta.zip and SHA256SUMS.txt; its legacy MIT rights remain intact.

- [Core Windows/Linux and Linux designer checks](https://github.com/larbob1/Lards-Speedometer/actions/runs/48945069530), [browser port and interaction checks](https://github.com/larbob1/Lards-Speedometer/actions/runs/48945069515), and [Qt source provenance](https://github.com/larbob1/Lards-Speedometer/actions/runs/48945069533) passed at the inspected Dev head.
- [Desktop Windows/Linux checks](https://github.com/larbob1/Lards-Speedometer/actions/runs/48944740394) passed on the preceding commit.
- [Source rebuild](https://github.com/larbob1/Lards-Speedometer/actions/runs/48945069560) built and installed Qt Base but failed configuring Qt SVG because raw -D arguments lacked the configure separator. The upstream Qt 6.12.1 parser explicitly forwards arguments after -- to CMake. Fix `364966e946ab47958989d44604e56c351ab1d97a`; [rebuild rerun](https://github.com/larbob1/Lards-Speedometer/actions/runs/49013084375) in progress at inspection. No source-built browser acceptance yet.
- Mod loader source had silent rejection paths for supported ABI tables. Diagnostic change `092b9a4326110bee5e104ea926ce65f2d9b803e6` distinguishes missing callbacks, incompatible host/build, missing mod directory, duplicate state, invalid selection, each registration stage and overlay/initialization exceptions. No allowlist changes; do not infer the reported gameplay regression's root cause from this change. [SDK CI](https://github.com/larbob1/Lards-Speedometer/actions/runs/49013133387) and [core CI](https://github.com/larbob1/Lards-Speedometer/actions/runs/49013133375) subsequently passed. ABI mismatch may still be silent because calling an incompatible logger would be unsafe.
- Main's deployment workflow requires the old workflow name Web designer checks; Dev uses Web designer port checks. Dev currently uploads review evidence only, not speedo-web-designer-site. Resolve the mismatch on the eventual reviewed release path, not by bypassing the missing artifact or publishing an unreviewed binary. Public site not verified.
- New GPL mod CI validates a package but withholds binary upload pending SDK distribution review. Web corresponding source, linked dependencies and runtime notices remain open. Keep both holds. Current host/API/build, Windows/Proton gameplay and paired performance evidence remain missing.

### Evidence-based readiness rubric

Equal weight across 14 components; each row has four equally weighted milestones, listed in order. [x] denotes evidence from the inspected baseline or historical builds where stated, not a new test of the diagnostic patch. [ ] denotes missing evidence. Percentages are milestone coverage, not a probability of success. Do not award new credit merely for edits or pending CI. Optional desktop binary distribution is not a mandatory release gate; desktop score tracks implementation and usability only.

| Component | Milestones | Coverage |
| --- | --- | ---: |
| Core speedometer | [x] source implementation; [x] core CI; [x] historical pinned SDK compilation; [ ] gameplay | 75% |
| Built-in designs | [x] templates; [x] core layout tests; [x] designer integration; [ ] actual game verification | 75% |
| Custom themes | [x] parser/catalog; [x] regression tests; [x] runtime integration; [ ] game import/restart | 75% |
| Configuration and persistence | [x] implementation; [x] preference tests; [x] synthetic runtime integration; [ ] actual restart | 75% |
| In-game controls | [x] controls and queue; [x] synthetic tests; [x] historical adapter build; [ ] host input lifecycle | 75% |
| Desktop designer | [x] implementation; [x] Windows/Linux builds; [x] GUI tests; [ ] manual drag/dialog acceptance | 75% |
| Web designer | [x] existing Qt port; [x] two-engine startup; [x] instrumented interaction and real file gestures; [ ] source-built/manual production acceptance | 75% |
| Automated testing | [x] core matrix; [x] designer/browser tests; [x] provenance and historical SDK/package tests; [x] required automated candidate checks green (scoped evidence reconciliation below) | 100% |
| Licensing and distribution | [x] project policy and legacy notices; [x] staged dependency evidence; [ ] SDK and browser linked-source/security review; [ ] durable complete source offer | 50% |
| Windows compatibility | [x] pinned SDK x64 compilation; [x] historical PE/package audit; [ ] clean actual host launch; [ ] functional/stability acceptance | 50% |
| Proton compatibility | [x] documented preflight and test procedure; [ ] verified host launch; [ ] functional acceptance; [ ] extended stability | 25% |
| Performance validation | [x] documented synthetic baseline; [ ] paired gameplay runs; [ ] render timing; [ ] sufficient evidence of targets | 25% |
| Release packaging | [x] legacy prerelease assets; [x] historical package and checksum audit; [ ] reviewed candidate permanent assets; [ ] final clean installation/release reconciliation | 50% |
| GitHub Pages deployment | [x] main deployment workflow; [ ] matching reviewed artifact; [ ] deployment; [ ] live website acceptance | 25% |
| **Overall** | **34 of 56 milestones** | **61% (rounded)** |

The previous 76% estimate is not directly comparable because its scoring rubric was unspecified. The lower baseline reflects unresolved acceptance gates, not evidence of a new regression. Highest priority: obtain pinned SDK CI and investigate actual host rejection with logs, preserving compatibility checks. Independently follow the source rebuild and complete dependency distribution review. Do not promote main or publish stable 1.0 yet.

### SDK distribution evidence follow-up

The diagnostic candidate at 092b9a4 passed pinned SDK compilation, synthetic adapter tests, PE inspection and archive round-trip in run 49013133387. The DLL imports only imgui.dll and KERNEL32.dll in that audit; the package contains no loader, game files or Qt runtime. The run did not upload a redistributable mod. The SDK publisher's [beta release notes](https://git.gtahub.st/jack/mod-sdk/releases/tag/v1.6.0-beta.1) report LarpCity 1.2.4 on build 1794606036, not 1.3.1. Exact tagged license text could not be retrieved during this review; public licensing descriptions are not a substitute for inspecting the exact SDK components.

Commit cc78e8b1fd9fc0e9c9452e5f952b34b269fb2137 extends the existing binary-audit artifact with a metadata-only inventory of every extracted, checksum-pinned SDK file (relative path, size and SHA-256), candidate notice paths, archive digest and project commit, plus imported symbol evidence. [SDK inventory run](https://github.com/larbob1/Lards-Speedometer/actions/runs/49013420149) was pending at inspection. No SDK binary or SDK file content is copied into the audit artifact by this new step. Next: inspect the resulting inventory, verify applicable license texts and actual build inputs against the exact source revision, and establish durable access to required corresponding source before any binary distribution. Do not bundle the external loader or ImGui runtime merely to satisfy a dependency. No license or compatibility gate is closed by this change.

Readiness remains 33/56 (59% rounded); no newly completed milestone has sufficient evidence yet.

### SDK inventory verification

Run [49013420149](https://github.com/larbob1/Lards-Speedometer/actions/runs/49013420149) passed. Downloaded audit artifact 16633716774; independently verified ZIP SHA-256 4e80096e56eccc1139cd027ff80d158e97689e474d931cec986bfe34ab1ba865 and ZIP CRCs. Its inventory lists 129 files matching the expected pinned SDK archive digest. Three notice candidates were identified, but review of the complete inventory found a fourth, ragetools-LICENSE.txt, missed by the prefix-only selector. The package contains imgui.lib and CMake configuration files; the PE audit confirms runtime imports imgui.dll and KERNEL32.dll. The SDK publisher's beta.1 release notes declare MIT for ModSDK and ImGui, BSD-2-Clause for MinHook, MIT for rage.tools data and CC BY 4.0 for NativeDB parameter data. These are publisher declarations, not an assessment of actual linked contents.

Commit 1be095d02daedef41b95019e09f04c365076f372 broadens the notice selector and retains exactly the four observed notice files in the audit artifact, verifying each copied digest against the inventory. No SDK binaries or headers are included. Review the actual notices and build inputs after CI passes; no distribution approval yet. The port workflow at 364966e passed again (49013084361); source-built Qt workflow 49013084375 remained in progress at inspection. No newly completed release milestone; 33/56 remains the baseline.

### Exact SDK notice review and candidate packaging

Run 49013680740 passed. Independent inspection of audit artifact 16633472368 verified the ZIP digest and CRCs and all four exact notice digests against the pinned inventory. The actual texts and remaining corresponding-source gates are documented in [ModSDK distribution evidence](modsdk-distribution.md). Commit a29d4bdee093711743c0a0b184a0e9d9dbd1e976 stages the four SDK notices and source-access document in the experimental ZIP and verifies their archive round-trip hashes. Binary distribution remains held. No new readiness milestone is complete: 33/56 (59%).

### Runtime persistence and Qt source-build verification

Commit 9df12bd29fd8d585f436a397108f1a3017fd5aaa adds control-thread retries for failed explicit configuration saves (two-second delay, maximum three attempts, no retries during unfinished position editing). Windows/Linux core jobs and the pinned SDK build passed; the change does not diagnose the reported real-game failure. Synthetic benchmark run 49014158742 reports median CPU draw-command costs of 9.2 ns/frame hidden, 30.8 Minimal, 41.3 Digital Sport, 105.2 Classic Analog, 46.9 Vice Neon and 211.3 for a 32-layer custom layout. These do not measure host rendering, GPU time or actual FPS.

Source rebuild run 49013084375 completed Qt Base/SVG compilation and installation, designer linking against rebuilt Qt and Chromium/Firefox startup checks successfully. Commit b63cd6a5cea571522aac23e1f986690724bbf53d adds the existing full browser interaction suite on a separate source-built instrumented target and strengthens rejection of vendor target-library/plugin references. Only build/test evidence is retained. Source-built manual production acceptance, exact notice reconciliation and public distribution remain gated. No additional full rubric milestone is complete yet: 33/56 (59%).

### Source-built browser interaction and actual SDK inputs

Run [49014336984](https://github.com/larbob1/Lards-Speedometer/actions/runs/49014336984) passed the separate source-built browser interaction target in Chromium and Firefox (real file export/import, invalid import rejection, templates, units and history). Production startup also passed in both engines. Manual production mouse/keyboard acceptance and distribution remain outstanding. Source-built notice reconciliation run 49014589964 is running.

The SDK audit run [49015423031](https://github.com/larbob1/Lards-Speedometer/actions/runs/49015423031) passed. Independently verified artifact 16634800907, including ZIP digest and CRCs. All seven file comparisons matched; tracked SDK build inputs were three upstream-identical headers and imgui.lib. See [distribution evidence](modsdk-distribution.md) for hashes and limitations. A new CI gate enforces those inputs and correspondence. The fast web-packaging job in run 49015672044 passed the 11 new staging regressions and six existing site-packaging tests. The complete rubric remains 33/56 (59%): manual production acceptance and the combined dependency/source review are not yet complete.

### Clean source rebuild and Firefox regression

Run 49016476534 passed the exact ImGui import-library structural gate. Run [49016672227](https://github.com/larbob1/Lards-Speedometer/actions/runs/49016672227) also passed the packaged-project-source rebuild and adapter tests. Verified audit artifact 16633844715 confirms matching direct dependencies but different original/rebuilt hashes. See modsdk-distribution.md for exact digests and limited dependency security screening.

Run 49016294495 passed production startup in both browsers and Chromium interaction, but Firefox timed out on malformed-theme rejection after the oversized import. Commit 3cce7756a894ace8ca370eafba4d394ac1274c8a adds per-import completion acknowledgement and distinct filenames; callback errors are no longer swallowed by the read catch. Rerun 49016901086 is pending. Prior source-built interaction success is historical evidence, not verification of the new correction. Rubric remains 33/56.

### Browser import correction and release-candidate coverage

Run [49016901086](https://github.com/larbob1/Lards-Speedometer/actions/runs/49016901086) passed production startup and the corrected interaction suite in both Chromium and Firefox. Each browser recorded three import completions: oversized file result -1 (0 bytes), malformed file result 1 (10 bytes, parser rejection), valid round trip result 1 (98 bytes). The assertions and state-preservation checks passed. Core and desktop designer checks at 3cce775 passed. This is a successful rerun, not proof of absence of intermittent failures.

The source-built workflow now triggers on relevant designer, core, packaging, license and browser-test changes rather than only changes to the Qt reconstruction scripts. The production-shaped site must also pass verify_site.py after notice staging; this checks the actual file set, source identity, hashes and exclusion of test instrumentation. Review evidence only is still uploaded. No Pages deployment is enabled.

The original runtime malfunction remains untriaged on the actual host. The minimum evidence to proceed is the existing loader log entries for LardsSpeedo, exact host and game build, and whether the manifest is enabled. This can be collected without installing a new candidate. See local-test-report.md. Current readiness stays 33/56.

### Verified standalone recipe and notice staging

Run [49017292683](https://github.com/larbob1/Lards-Speedometer/actions/runs/49017292683) passed the standalone recipe from the packaged source. Independently verified audit 16635411189; the DLL hashes differed and direct dependencies matched. Run [49014589964](https://github.com/larbob1/Lards-Speedometer/actions/runs/49014589964) completed successfully, including source-built notice staging and both browser interaction suites. Independently verified evidence archive 16635540588 (SHA-256 c6868168164ea1abd7239cfddacc3e7b6c2afe388c07dc811e6940fad430bb45, CRCs passed). This run predates the most recent Firefox correction and integrated site verifier; newer source-built run 49017484682 remains in progress. Neither evidence archive contains an installable release or public website binary. Readiness remains 33/56.

### Integrated source-built browser gate and installed-mod diagnostics

Run [49017484682](https://github.com/larbob1/Lards-Speedometer/actions/runs/49017484682), commit 00b409c4227f4278e34662fc9ce1910e42d315a7, passed the full source-built pipeline including the corrected Firefox and Chromium interaction suite and the integrated deployment verifier. Independently verified artifact 16635926731, SHA-256 f7ebba9d3e6090d7e7fecd0118b161a4704ea45afe28e09f69d0aebb73c28e1c, ZIP CRCs, all 301 indexed Qt notice digests/sizes and all 323 staged license-directory file digests. 51 declared references, zero unresolved references or parse issues, nine Emscripten notices, 17 linked archive references, 335 staged files verified by CI. The independent artifact contains metadata only, not the other production assets; their checksums were checked within CI. This does not authorize deployment or replace manual production acceptance.

SDK run 49018589646 passed minimal standalone reconstruction and CMake generation source discovery. Audit 16634879867 independently verified. The diagnostic collector's seven tests passed in the web-packaging job of run 49018842976. The collector is ready for read-only triage; actual loader information is the next essential input. There is no verified gameplay recovery. No changes to the scoring rubric (33/56).

### Self-contained candidate packaging verified

Run [49019476902](https://github.com/larbob1/Lards-Speedometer/actions/runs/49019476902) passed reconstruction from the packaged project source and included minimal SDK build inputs. Independently verified metadata ZIP 16636556019 and its recorded identities (see modsdk-distribution.md). Core run 49019476970 passed all four jobs. Technical reconstruction is no longer an open implementation task; final distribution review and permanent approved release assets remain open. Browser runs 49019295162 and 49018107202 were still active at inspection. The next actual gameplay action is to obtain the existing installed-mod diagnostic summary and exact host/API/build; no change to installed files is required for this step. No new public binary was produced. Rubric stays 33/56.

### Distribution decision and current test status

Core run 49019882204 completed successfully; browser port runs 49019071753 and 49019295162 passed. The latest SDK run 49019882207 and source-built run 49018107202 were in progress at inspection. The self-contained mod rebuild gate is already verified. The remaining GPL-only in-process host boundary determination is recorded in modsdk-distribution.md, including an optional section 7 linking-permission route requiring copyright-holder authority and review. No license changes or binary upload authorized. Obtain existing installed-mod diagnostics to address gameplay failure; further infrastructure expansion is not an alternative to host evidence. Readiness stays 33/56.

### Automated candidate coverage reconciliation (2026-12-12)

At inspected Dev head `53f3df3c4627ee22019b30eaf2a9433261260113`:

- [Core matrix and packaging, 49034180253](https://github.com/larbob1/Lards-Speedometer/actions/runs/49034180253): all four jobs passed at that head.
- [Browser port, 49030935180](https://github.com/larbob1/Lards-Speedometer/actions/runs/49030935180) and [source-built browser, 49030935177](https://github.com/larbob1/Lards-Speedometer/actions/runs/49030935177): passed at `03e0a64`, including corrected musl notice staging and both browser interaction suites. Subsequent changes through the inspected head are documentation and the independent source-preservation workflow, not browser implementation or build inputs. Browser port also passed at `83a6867` (49033677087).
- [ModSDK build, 49020081113](https://github.com/larbob1/Lards-Speedometer/actions/runs/49020081113): passed at `7942dbac`. Comparison to inspected Dev shows ten subsequent commits touching web tooling, documentation and core CI, not mod implementation, SDK packaging or SDK build recipe.
- [Desktop designer, 49018107164](https://github.com/larbob1/Lards-Speedometer/actions/runs/49018107164): Windows and Linux passed at the earlier `f3de277` revision. The comparison to inspected Dev shows no changes to native designer implementation, core implementation, native designer workflow or CMake build configuration; later changes include SDK packaging, diagnostics and browser tooling. The Linux desktop job also passed at the inspected head.
- [Source preservation, 49034180372](https://github.com/larbob1/Lards-Speedometer/actions/runs/49034180372): passed. Draft release ID 479888080, tag browser-source-03e0a64, contains both exact source and evidence ZIPs with matching GitHub asset digests. This is durable private backup, not an approved public source offer or installable candidate.

Award the final automated-testing milestone on scoped evidence for the unchanged components, not a claim that every job ran at the identical SHA. Current score **34/56 (61% rounded)**; earlier 33/56 entries above are historical. Recheck affected jobs if any relevant inputs change. An exact final release candidate still needs a release-time validation matrix. No additional milestone is awarded for private source preservation, no distribution hold is lifted, and no actual gameplay, performance or manual production acceptance is inferred. The next required local evidence remains the installed-mod diagnostics and exact host/API/build.
