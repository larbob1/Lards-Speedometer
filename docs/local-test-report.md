# First local test: Lard's Speedo

Use this report for the first controlled offline test. The mod is experimental. No gameplay result has been recorded yet.

## Current candidate status

No new GPL binary is available for distribution yet. A verified SDK compilation, package validation and independent source rebuild is [run 49017292683](https://github.com/larbob1/Lards-Speedometer/actions/runs/49017292683), commit `33071c0bbd3ae7f0fac71b56c0a11bfca2f711e9`. This run retained audit metadata only, not an installable mod package. Do not attempt to install the audit ZIP. Historical prerelease builds must not be substituted for the current candidate when reporting acceptance.

For an authorized locally built or future released test candidate, record its source commit, matching CI run if applicable, ZIP and DLL SHA-256, and BUILD.txt identity. Verify the extracted package's SHA256SUMS.txt before activation. Leave the following functional phases untested until a candidate and compatibility evidence are available.

### Existing-installation failure triage (read-only)

If the previously installed speedometer no longer works, this information can be collected now without installing or modifying anything:

- Exact installed mod version, manifest's enabled setting, and DLL hash (if available).
- Host/loader name and version, actual game build ID and advertised ModSDK API version from existing logs or host documentation.
- Last known working host/game version, first failing version, and whether the host shows the mod as loaded, disabled or rejected.
- Existing loader messages mentioning the speedometer, failed native signatures, missing imports, incompatibility or callback registration. Copy only relevant lines and redact personal paths and credentials.
- Whether the game launches normally with the mod already disabled, if known; do not change the installation solely to complete this read-only report.

New source builds distinguish missing or incomplete game information, missing host/build identity and unsupported host/build in fixed log messages. Older installed builds may only report a generic incompatibility message or be rejected by the manifest before the adapter executes. Do not assume a loader version change implies a particular game build or API change. Do not bypass compatibility checks. This triage does not require a new binary.

## Phase 1: Read-only preflight

Fill these from local host documentation and existing logs; do not launch or modify the game yet.

- Host name/version:
- Game build:
- ModSDK API major/minor:
- Documented mod directory:
- Documented activation procedure:
- OS / Proton version / GPU driver:
- Exact package checksums verified: yes/no
- Host/build matches allowlist (larp or darner, build 1794606036, API 1.6 or compatible): yes/no/unknown

Stop if the compatibility information is missing or mismatched. A loader version alone is insufficient. Do not bypass the manifest or runtime check. Do not edit original game files or saves. The designer is not needed for testing.

## Phase 2: Functional tests

Only proceed when preflight passes. Use the host's documented mod installation/activation procedure in offline story mode. The package starts disabled. Keep a clean baseline with the mod disabled; compare against it so existing game issues are not attributed to the mod.

| Check | Pass / fail / not tested | Notes |
| --- | --- | --- |
| Disabled baseline launches; map and normal controls work | | |
| Enabled launch and exit | | |
| Hidden on foot, zero when stopped, plausible moving speed | | |
| F4 move, save and restore after restart | | |
| F11 select all four built-ins, Enter and Escape | | |
| Focus loss, pause/map, input release | | |
| Custom-bar.speedo import without designer | | |
| Custom selection persists after restart; missing theme falls back | | |
| No new crashes, stuck keys, or abnormal shutdown | | |

Stop on a crash, stuck input, incompatible loader, or unexpected game behavior. Exit the host before disabling/removing only the mod's own folder. Retain relevant redacted logs.

## Phase 3: Performance

Run only after functional tests pass. Keep scene, graphics settings, resolution, frame generation and Proton version unchanged. Compare at least three paired disabled/enabled runs. Record duration and tool used. Report baseline and enabled median FPS and frame-time percentiles; distinguish measured values from estimates. Target less than 1% FPS reduction; do not claim success without evidence. Actual render cost requires a reliable timing method.

| Pair | Disabled FPS | Enabled FPS | Disabled p95 frame time | Enabled p95 frame time | Notes |
| --- | --- | --- | --- | --- | --- |
| 1 | | | | | |
| 2 | | | | | |
| 3 | | | | | |

## Outcome

- First failing check, if any:
- Reproduction steps:
- Relevant redacted log excerpts:
- Overall result: pass/fail/blocked
- Untested items:

Do not promote a stable release until the intended platform's acceptance gates pass. See [full validation procedure](experimental-validation.md) and [release gates](release-readiness.md). 

## Optional read-only diagnostic collector

From the reviewed project source tree, with Python 3.11 or newer, run:

```sh
python3 tools/collect_mod_diagnostics.py "/exact/path/to/lards-speedo" --log "/exact/path/to/existing-loader.log"
```

Omit --log if its exact location is unknown. Select the mod-owned directory containing its manifest; do not point the collector at the game directory. It reads only the fixed manifest and DLL names, and optionally the last 1 MiB of the explicitly selected regular log file. It rejects symbolic links at these file paths, never scans other folders, launches the game or changes files, and emits a JSON summary with no raw log lines or local paths. Review the output before sharing. The collector recognizes distinctive adapter messages even when the loader omits the mod ID; generic messages such as native-signature failures still require a mod-name prefix to avoid attributing unrelated errors. A count of zero does not mean a failure did not occur: other log formats, older entries and messages not matching the known markers are not covered. Host version, game build and API version still need to be provided separately from existing host information. The collector is not an installation or compatibility bypass.
