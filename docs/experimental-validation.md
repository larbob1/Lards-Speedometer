# Experimental gameplay validation

This is an unreleased development build, not a compatibility promise. The first successful compilation was run 48841487822 at dfa17daf65afae12a50ec849841f5dda056ce7c4. The SDK archive is checksum-pinned. The binary was compiled for Windows x64 using ModSDK 1.6.0-beta.1; the same Windows DLL is the candidate for Proton. No Qt, designer, ModLard or game files are bundled.

## Verified experimental test candidate

Build commit `c726e0b95bb517d09c2c17fbfd35f815c49aab70`, [CI run 48848228457](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48848228457), passed compilation, x64 PE validation, entry-point inspection and extracted ZIP allowlist/checksum verification.

- [Mod ZIP artifact](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48848228457/artifacts/16556268486)
- [Binary audit artifact](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48848228457/artifacts/16556443222)
- Inner mod ZIP SHA-256: `0c840639ce3b1c3d4759216ec991058faf82012866c7dad458cc6e7b2a72122f`
- DLL SHA-256: `5907ab8eb9fef84c4384413f3680753157e6100a663705b02a820955b36af2b7`
- Direct PE dependencies: `imgui.dll` (host-provided, exact compatibility required) and `KERNEL32.dll`. No Qt or ModLard DLL imports.
- Exports: `modsdk_mod_api` and `modsdk_mod_load`. No hot-unload support.

GitHub may wrap the inner ZIP in an outer artifact archive; the ZIP checksum above applies to the inner ZIP. Artifacts are retained for 14 days. No actual host loading or game validation is implied. The public SDK lifecycle and overlay documentation could not be retrieved during the final audit; host compatibility, cleanup of partially registered callbacks and input-capture behavior remain verification gates.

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
