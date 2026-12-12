# Lard's Speedo

A free, open-source, customizable speedometer for Grand Theft Auto VI story mode, written in C++17. The mod targets Windows x64 and Proton; gameplay compatibility is still experimental.

**Source status:** The `main` branch contains newer experimental development source, not a new validated binary release. The download below is the historical v0.1.0 prerelease; its compatibility, checksums and license apply to that exact package only. Stable 1.0, new binary distribution and public web deployment remain gated. See [release readiness](docs/release-readiness.md).

## Features

- Four built-in designs: Digital Sport, Classic Analog, Minimal and Vice Neon.
- MPH and km/h, adjustable position, scale and opacity.
- Automatically hides when on foot.
- Import community-made speedometers and switch between them in-game.
- Saves your chosen speedometer and position.
- Optional standalone designer for creating and editing custom speedometers.

The mod displays vehicle speed without changing vehicle physics. The designer is not required to use the mod or import themes.

## Download and install

**v0.1.0 Experimental — not a stable release.** Windows/Linux core tests, SDK compilation and package integrity checks passed for the candidate below. Gameplay compatibility and performance have not been verified.

1. Download [LardsSpeedo-beta.zip](https://github.com/larbob1/Lards-Speedometer/releases/download/v0.1.0-experimental.1/LardsSpeedo-beta.zip) from the [published v0.1.0 experimental prerelease](https://github.com/larbob1/Lards-Speedometer/releases/tag/v0.1.0-experimental.1).
2. Verify the downloaded ZIP SHA-256 against the value below and the extracted files against the package's internal `SHA256SUMS.txt`. The release ZIP was renamed for distribution; compare its hash rather than relying on the original filename in the external checksum list.
3. With the game closed, confirm that the loader supports the required ModSDK API, host and game build.
4. Extract the `lards-speedo` folder into the compatible loader's documented mods directory.
5. The mod is disabled by default. Enable it only through the documented loader procedure after compatibility is confirmed. Use offline story mode.

**Requirements:** A compatible ModSDK 1.6 host (larp or darner), game build `1794606036`, and compatible host ImGui runtime. LarpCity 1.3.1 and Proton gameplay compatibility are not confirmed. Do not bypass compatibility checks or change original game files or saves. Restart the host to disable or remove the mod; hot unload is not supported.

**Candidate source:** [54eea7d4738af0968299269bfb0c364e6db00df5](https://github.com/larbob1/Lards-Speedometer/commit/54eea7d4738af0968299269bfb0c364e6db00df5)

Published ZIP SHA-256:
```text
b0ee4872a277c3c7b36f7e7a2babdca2bc1099e0f003c48b85214921391d94e1
```

DLL SHA-256:
```text
47ae716a4f288951fb9307cc2e57c7a8a97cee1d6f22b54084f90d458b1120e2
```

[Build and package checks](https://github.com/larbob1/Lards-Speedometer/actions/runs/48916701361) · [Core tests](https://github.com/larbob1/Lards-Speedometer/actions/runs/48916701497) · [Compatibility and testing guide](https://github.com/larbob1/Lards-Speedometer/blob/54eea7d4738af0968299269bfb0c364e6db00df5/docs/experimental-validation.md)

The published ZIP's GitHub asset digest matches the verified CI candidate. The permanent mod download is available under [Releases](https://github.com/larbob1/Lards-Speedometer/releases). Designer CI artifacts remain temporary.

## Controls

| Key | Action |
| --- | --- |
| F4 | Enter movement mode |
| Arrow keys while moving | Reposition the speedometer |
| F4 again / Escape while moving | Finish moving and save changes |
| F11 | Open the speedometer selector |
| Up / Down | Browse speedometers |
| Enter | Select and save |
| Escape / F11 while selecting | Close the selector |

## Customize

Copy `speedo.conf.example` to `speedo.conf` inside the mod folder to configure units, scale and opacity before first launch. Edit the configuration with the game closed.

To import a custom speedometer, copy its `.speedo` file into `lards-speedo/themes/`, then open F11 and select it. Use a filename such as `My-Speedometer.speedo` (letters, numbers, hyphens or underscores). No designer is required.

In current development source, defaults are used when no config exists; a changed-position save or theme selection creates a config. Opening F11 or losing focus also finishes active movement and saves any changed position.

## Speedometer Designer

Design your own speedometer, choose a template, customize its layers and preview how it looks at different speeds.

**Web edition: not yet approved for publication.** The source-built browser designer is under validation; once approved, it will run directly in your browser without installing anything or requiring the game. See [web designer documentation](web-designer/README.md).

How to use a custom design:
1. Open the designer and create or edit a speedometer.
2. Export a `.speedo` file.
3. Copy the file into the mod's `lards-speedo/themes/` folder.
4. In the game, press F11 and select your design.

Until the web edition is available, you can use the [optional desktop designer](designer/README.md) ([Windows download](https://github.com/larbob1/Lards-Speedometer/actions/runs/48918866762/artifacts/16592428409) · [Linux download](https://github.com/larbob1/Lards-Speedometer/actions/runs/48918866762/artifacts/16592497866)). These are temporary experimental CI downloads. Windows requires matching Qt 6.8.3 and VC++ runtime; Linux requires Qt 6 Widgets.

## Source and license

The current source is available here on `main`; ongoing development continues on [Dev](https://github.com/larbob1/Lards-Speedometer/tree/Dev). See [integration notes](docs/integration.md), [compatibility and validation](docs/experimental-validation.md), and [release readiness](docs/release-readiness.md). Stable releases will follow compatibility, gameplay and distribution validation.

[GPL-3.0-only License](LICENSE) · [Licensing and source](NOTICE.md)

New versions of the mod, desktop designer and web designer use GPLv3. The published v0.1.0 experimental prerelease remains under its original [MIT license](LICENSE-MIT-legacy.txt). Earlier desktop CI builds retain their original license. Third-party components retain their own terms.
