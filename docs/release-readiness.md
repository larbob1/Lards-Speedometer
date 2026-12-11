# Release readiness and local handoff

Status: experimental, feature frozen, no game validation yet. Do not promote main or publish a stable release simply because CI passes.

## Verified evidence

- Mod build c104a9653ca1f06513c84e3f2aa534e64faeaad8: [SDK adapter and package audit](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48855900136), [core checks](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48855900099).
- Subsequent UI recovery regression tests: [Windows/Linux core checks](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48856100368).
- Standalone designer: [Windows/Linux interactive smoke and package checks](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48855480535). Native file dialogs and actual mouse dragging are not covered.
- Synthetic render performance is documented in [integration notes](integration.md); it is not an in-game benchmark.
- Exact candidate links and hashes: [experimental validation](experimental-validation.md).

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

1. With the game closed, identify host version, API, game build and documented mod directory/activation procedure from existing logs and documentation. Read-only first. Do not modify original game files or saves. Do not collect credentials or unrelated personal information.
2. Compare against the current manifest and runtime allowlist. LarpCity 1.3.1 alone is not proof of compatibility. If any requirement is unknown or does not match, report that and stop.
3. Once compatibility is established, verify the exact downloaded package against the named CI artifact and its checksums. Keep the package disabled until ready for a controlled offline story-mode test.
4. Follow the acceptance sequence in experimental-validation.md. Stop at the first safety/stability failure. Keep game saves and original game data untouched.
5. Return results per gate (pass/fail/not tested), exact artifact commit, host/API/build, OS/Proton/driver, symptoms and redacted relevant logs. Report performance separately.

No new remote feature work is necessary without a concrete failing test or identified defect. Keep Dev experimental until the release gates for the intended supported platform are satisfied. Do not advertise untested platforms as supported.
