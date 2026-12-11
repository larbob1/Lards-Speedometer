# Lard's Speedo

A free, MIT-licensed, display-only GTA VI speedometer mod targeting Windows and Proton.

## Requirements
- Four built-in themes: Digital Sport, Classic Analog, Minimal, Vice Neon.
- Custom themes and optional offline visual editor: see [custom theme roadmap](docs/custom-themes.md).
- The mod must work and import/select downloaded .speedo files without the designer, Qt, or any companion app. The designer is only for creating or editing designs and is distributed separately.
- MPH and km/h; hide when outside a vehicle or telemetry is unavailable.
- Read-only telemetry through a verified compatible interface. No gameplay, physics, save or original game file changes. Offline story mode only.
- Target less than 1% FPS impact; benchmark before claiming success. Sample telemetry at 20 Hz initially, cache static graphics and avoid per-frame allocations where practical. No network requirement.

## Controls (experimental; gameplay validation pending)
- Press F4 to enable movement, use arrow keys to position the speedometer, then press F4 again to save and exit movement mode.
- Press F11 for the theme list. Up/down highlights a theme; Enter confirms. F11/Escape closes. Custom entries display their exact filenames.
- Units, scale and opacity remain in speedo.conf. No general settings menu or ModLard dependency.

## Development
Feature scope is frozen. See [release scope and acceptance gates](docs/release-scope.md). Finish existing requirements before considering additions.

`Dev` is the development branch; `main` is reserved for validated releases.

First build an independent speed conversion and display model with synthetic tests. Select the game adapter only after verifying the supported modding interface. Test rendering and performance on Windows and Proton before release.

## Status
The independent core, built-in and custom themes, runtime persistence, keyboard controls and optional designer are implemented. The experimental Windows x64 DLL compiled against the checksum-pinned ModSDK 1.6.0-beta.1 in [CI run 48841487822](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48841487822). The host has not yet been tested in gameplay. See [experimental validation](docs/experimental-validation.md) for acceptance gates. Experimental build artifacts are retained by the ModSDK workflow when packaging succeeds; no stable release is available.
