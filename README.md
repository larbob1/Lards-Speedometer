# Lard's Speedo

A free, open-source speedometer for GTA VI story mode. Designed for Windows and Proton.

**Experimental:** Automated tests, SDK compilation and package integrity checks pass. Gameplay compatibility and performance are not yet verified. The designer is not required to run the mod or import custom speedometers.

## Features
- Four built-in speedometers: Digital Sport, Classic Analog, Minimal and Vice Neon.
- Import and switch between custom speedometers.
- MPH or km/h, adjustable position, size and opacity.
- Automatic settings saving and hiding when on foot.

## Install
1. Read the [experimental validation and distribution notes](docs/experimental-validation.md) before obtaining a package. New GPL binary downloads are on hold; CI audit artifacts are not installable mod packages. Use only an authorized package matching your host and game build. GitHub Actions may wrap an older installable ZIP in a second archive.
2. Extract the `lards-speedo` folder into your compatible ModSDK host's mods directory.
3. Verify compatibility before enabling the mod through the host, then launch story mode.

Requires a compatible ModSDK 1.6 host and game build `1794606036`. The experimental package is disabled by default. See [testing and compatibility notes](docs/experimental-validation.md). Exact LarpCity installation and activation steps remain unverified.

## Controls
| Key | Action |
| --- | --- |
| F4 | Enter movement mode |
| Arrow keys | Move speedometer |
| F4 again / Escape while moving | Finish movement and save changes |
| F11 | Open speedometer list |
| Up / Down + Enter | Select and save |
| Escape / F11 while selecting | Close list without changing theme |

To configure units, size or opacity before the first launch, copy the packaged `speedo.conf.example` (source checkout: `config/speedo.conf.example`) to `speedo.conf` inside the mod folder. Edit with the host closed. If no config exists, the mod uses defaults and creates a config after an explicit changed-position save or theme selection. Opening F11 or losing focus also finishes active movement and saves any changed position.

## Import speedometers
1. Copy a downloaded `.speedo` file into `lards-speedo/themes/`. Use a name such as `My-Speedometer.speedo` (letters, numbers, hyphens or underscores).
2. Press F11, select its filename and press Enter.

## Designer
Create or edit custom speedometers using the optional standalone [Lard's Speedo Designer](designer/README.md). No game required.

[GPL-3.0-only license](LICENSE) · [Licensing and source](NOTICE.md) · [Development notes](docs/integration.md)

New versions of the mod and both designers use GPLv3. The published v0.1.0 experimental release remains MIT-licensed; see the [original license notice](LICENSE-MIT-legacy.txt). Third-party components retain their own licenses.
