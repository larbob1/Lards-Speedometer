# Lard's Speedo

A free, open-source, customizable speedometer for Grand Theft Auto VI story mode, written in C++17. The mod targets Windows x64 and Proton; gameplay compatibility is still experimental.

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

1. Download the [Windows x64 mod ZIP](https://github.com/larbob1/Lards-Speedometer/actions/runs/48916701361/artifacts/16591132309). GitHub Actions may require sign-in and wrap the mod ZIP in a second archive.
2. Verify the inner ZIP SHA-256 against the value below and the extracted files against `SHA256SUMS.txt`.
3. With the game closed, confirm that the loader supports the required ModSDK API, host and game build.
4. Extract the `lards-speedo` folder into the compatible loader's documented mods directory.
5. The mod is disabled by default. Enable it only through the documented loader procedure after compatibility is confirmed. Use offline story mode.

**Requirements:** A compatible ModSDK 1.6 host (larp or darner), game build `1794606036`, and compatible host ImGui runtime. LarpCity 1.3.1 and Proton gameplay compatibility are not confirmed. Do not bypass compatibility checks or change original game files or saves. Restart the host to disable or remove the mod; hot unload is not supported.

**Candidate source:** [54eea7d4738af0968299269bfb0c364e6db00df5](https://github.com/larbob1/Lards-Speedometer/commit/54eea7d4738af0968299269bfb0c364e6db00df5)

Inner ZIP SHA-256:
```text
b0ee4872a277c3c7b36f7e7a2babdca2bc1099e0f003c48b85214921391d94e1
```

DLL SHA-256:
```text
47ae716a4f288951fb9307cc2e57c7a8a97cee1d6f22b54084f90d458b1120e2
```

[Build and package checks](https://github.com/larbob1/Lards-Speedometer/actions/runs/48916701361) · [Core tests](https://github.com/larbob1/Lards-Speedometer/actions/runs/48916701497) · [Compatibility and testing guide](https://github.com/larbob1/Lards-Speedometer/blob/54eea7d4738af0968299269bfb0c364e6db00df5/docs/experimental-validation.md)

The hashes above are from the candidate's CI build logs. Actions artifacts are temporary; see [Releases](https://github.com/larbob1/Lards-Speedometer/releases) for permanent packages when published.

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

To import a custom speedometer, copy its `.speedo` file into `lards-speedo/themes/`, then open F11 and select it. Use a filename such as `My-Speedometer.speedo`. No designer is required.

## Speedometer Designer

Create, edit, preview and export your own speedometers using the optional standalone designer. It runs independently of the game.

- [Linux designer](https://github.com/larbob1/Lards-Speedometer/actions/runs/48916701351/artifacts/16591037331) — current candidate; requires system Qt 6 Widgets.
- [Windows designer](https://github.com/larbob1/Lards-Speedometer/actions/runs/48855480535/artifacts/16561415006) — older passing experimental candidate (`e90cb3ac`); requires matching Qt 6.8.3 and VC++ runtime. The current Windows GUI test times out, so a new Windows designer package is not offered yet.
- [Designer installation and usage guide](https://github.com/larbob1/Lards-Speedometer/blob/Dev/designer/README.md)
- [Custom theme format](https://github.com/larbob1/Lards-Speedometer/blob/Dev/docs/custom-themes.md)

A browser-based designer is planned for GitHub Pages. It is not yet available.

## Source and license

Development source is available on the [Dev branch](https://github.com/larbob1/Lards-Speedometer/tree/Dev). Stable releases will follow compatibility and gameplay validation.

[MIT License](LICENSE)
