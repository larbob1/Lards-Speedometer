# Lard's Speedo

A free, open-source speedometer for GTA VI story mode. Designed for Windows and Proton.

**Experimental:** Compiled successfully; gameplay compatibility and performance are not yet verified.

## Features
- Four built-in speedometers: Digital Sport, Classic Analog, Minimal and Vice Neon.
- Import and switch between custom speedometers.
- MPH or km/h, adjustable position, size and opacity.
- Automatic settings saving and hiding when on foot.

## Install
1. Download the experimental ZIP from [GitHub Actions](https://github.com/larbob1/Lards-Speedometer-/actions).
2. Extract the `lards-speedo` folder into your compatible ModSDK host's mods directory.
3. Verify compatibility before enabling the mod through the host, then launch story mode.

Requires a compatible ModSDK 1.6 host and game build `1794606036`. The experimental package is disabled by default. See [testing and compatibility notes](docs/experimental-validation.md). Exact LarpCity installation and activation steps remain unverified.

## Controls
| Key | Action |
| --- | --- |
| F4 | Enter movement mode |
| Arrow keys | Move speedometer |
| F4 again | Save position |
| F11 | Open speedometer list |
| Up / Down + Enter | Select and save |
| Escape / F11 | Close list |

Change units, size and opacity in `speedo.conf`.

## Import speedometers
1. Copy a downloaded `.speedo` file into `lards-speedo/themes/`. Use a name such as `My-Speedometer.speedo` (letters, numbers, hyphens or underscores).
2. Press F11, select its filename and press Enter.

## Designer
Create or edit custom speedometers using the optional standalone [Lard's Speedo Designer](designer/README.md). No game required.

[MIT license](LICENSE) · [Development notes](docs/integration.md)
