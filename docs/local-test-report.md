# First local test: Lard's Speedo

Use this report for the first controlled offline test. The mod is experimental. No gameplay result has been recorded yet.

## Exact candidate

- Build: 8b12e7a0cf07fe50c2ee637a0a599b64c91d5eda
- [Download mod](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48856327776/artifacts/16561560534)
- [Passing build and audit](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48856327776)
- Inner ZIP SHA-256: 5c57f5114672fe7231cbf04c89eefa76be4b7fe6c97d4e213050602b158489d4
- DLL SHA-256: db455263ce8e00b5b74f72f150093569bd4ccbf36baf564a59d3f36229e5b4fc
- Extract both archive layers if present. On Linux, from the extracted mod directory, run `sha256sum -c SHA256SUMS.txt`. Stop if any checksum fails.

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
