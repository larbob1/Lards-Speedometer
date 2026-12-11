# Experimental gameplay validation

This is an unreleased development build, not a compatibility promise. The first successful compilation was run 48841487822 at dfa17daf65afae12a50ec849841f5dda056ce7c4. The SDK archive is checksum-pinned. The binary was compiled for Windows x64 using ModSDK 1.6.0-beta.1; the same Windows DLL is the candidate for Proton. No Qt, designer, ModLard or game files are bundled.

## Verified experimental test candidate

The latest verified candidate at the time of this document update is build commit `b1f48c9e70d75939ca22e0dfa71c9c831f70afb1`, [CI run 48853004501](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48853004501). It passed exact-header SDK adapter tests (including host/build rejection), x64 compilation, PE inspection and extracted ZIP verification. Core Windows/Linux and Linux designer tests passed at run 48853004376.

- [Mod ZIP artifact](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48853004501/artifacts/16559202465)
- [Binary audit artifact](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48853004501/artifacts/16558028155)
- Inner mod ZIP SHA-256: `de3e448e438cac16e2dc95338bcdfc165536bd8efe8594a4f6008349d96accbb`
- DLL SHA-256: `8c7fc11890c984ea2aa77cd6977588bc8ef69ed1c87ab0e3372330338647b66a`
- Pinned SDK header SHA-256: `ca73f33404e291937c2efbfc2f6052233e23d9492ddad10d034846262bd47688`

**Package identity:** This guide is also copied into later builds as EXPERIMENTAL.md. The reference hashes above describe only the named historical candidate, not every subsequent package. For the downloaded package itself, use its BUILD.txt and SHA256SUMS.txt and the matching CI run. GitHub may wrap the inner ZIP in an outer archive. Artifacts expire after 14 days.

The earlier binary audit verified imgui.dll (host provided) and KERNEL32.dll imports, without Qt or ModLard. The current build passes the same audit gate. No hot-unload support. Exact-header tests confirm the capture function returns void, but do not demonstrate capture behavior or loader cleanup after a rejected registration. Host compatibility, input release, cleanup and actual FPS remain unverified.

## Handoff order

Start with compatibility identification and a read-only review of host logs and documented requirements. If any build, ABI or activation requirement is unknown or mismatched, stop before loading the mod. After compatibility is established, validate the existing checklist in order: basic display, input recovery, custom selection and persistence, then performance. Record the exact tested artifact and results. Do not promote main or publish a stable release until the acceptance gates are satisfied.

## Before a live test
- Confirm the host's documented mod directory, API version, game build and manifest activation procedure. The current candidate admits game build 1794606036 and larp/darner host identifiers only. Do not bypass this gate to force an incompatible build.
- Confirm permission to run the mod offline in story mode, and use an isolated mod installation; no original game files or saves may be modified.
- The package is disabled by default. Do not enable until the host and build match. The loader's exact activation mechanism must be verified for the target host.
- Preserve the package hash and source commit, report host/game versions, OS, Proton version where applicable, graphics settings and frame-generation state.
- Stop testing if input capture cannot be released, the game stalls, the overlay is incorrect or the host reports an incompatibility. Remove only the mod-owned directory after exiting the host; never delete game data.

## Acceptance checklist
1. Cold start with no configuration or themes: no crash; no speed on foot; speed appears in vehicle; compare against a trustworthy reference including zero.
2. Enter and leave a vehicle repeatedly. Verify invalid/stale speed disappears. Verify menus, pause, map, focus loss and return to game.
3. F4 enters movement; arrows reposition; F4 saves and returns normal controls. Escape is an emergency exit that saves a changed position. Check screen edges, focus loss, restart and failed config save. Verify ordinary keys outside modal mode are unaffected. Confirm queued input is discarded on focus loss and modal capture is released.
4. F11 lists four built-ins plus valid filenames. Select with arrows/Enter; cancel with Escape/F11. Verify input capture release in each case.
5. Copy the supplied custom-bar.speedo into the mod's themes directory; reopen F11 and select. Restart; remove the selected theme while the host is closed; confirm fallback. Try malformed theme data in the mod-owned folder and confirm it is ignored.
6. Repeat on Windows and Proton; no designer present. Check unload/exit by restarting the host; hot unloading is not supported by this candidate.
7. Compare identical offline scenes with the mod disabled and enabled, including custom and built-in themes. Use identical resolution, settings and frame generation. Record at least three paired runs, median FPS and frame-time percentiles. Report uncertainty; target <1% FPS reduction and <0.2 ms render overhead, not guaranteed. Do not change graphics settings mid-comparison.

## Report
- Source commit / package SHA-256:
- Host version / game build / API:
- OS / Proton / GPU driver:
- Checks 1–6 (pass, fail, not tested):
- Baseline and overlay measurements:
- Logs and reproduction steps (omit personal paths or credentials):
