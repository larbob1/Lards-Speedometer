# Lard's Speedo

A free, open-source, customizable speedometer for Grand Theft Auto VI story mode, written in C++17 and designed for Windows and Proton.

## Features

- Four built-in designs: Digital Sport, Classic Analog, Minimal and Vice Neon.
- MPH and km/h, adjustable position, scale and opacity.
- Automatically hides when on foot.
- Import community-made speedometers and switch between them in-game.
- Saves your chosen speedometer and position.
- Optional standalone designer for creating and editing custom speedometers.

The mod displays vehicle speed without changing vehicle physics or gameplay. The designer and ModLard are not required to use the mod or import speedometers.

## Download and install

**Experimental build:** Automated tests and compilation have passed, but in-game compatibility and performance have not yet been verified.

1. Download the [experimental Windows x64 mod ZIP](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48855900136/artifacts/16561565217). Sign in to GitHub if required. If GitHub supplies an outer archive, extract the inner ZIP as well.
2. With the game closed, verify that your mod loader supports the required ModSDK API and game build.
3. Extract the `lards-speedo` folder into your compatible loader's documented mods directory.
4. The mod is disabled by default. Enable it using the loader's documented activation procedure only after compatibility is confirmed.
5. Launch offline story mode.

**Requirements:** A compatible ModSDK 1.6 host (larp or darner), game build `1794606036`, and its compatible ImGui runtime. Compatibility with LarpCity 1.3.1 and Proton has not yet been confirmed. Do not bypass the build check or change original game files or saves.

See the [current experimental build and compatibility guide](https://github.com/larbob1/Lards-Speedometer-/blob/Dev/docs/experimental-validation.md) for verified downloads, checksums and testing notes. GitHub Actions artifacts expire after 14 days; newer builds are available under [Actions](https://github.com/larbob1/Lards-Speedometer-/actions).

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

- [Windows designer](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48855480535/artifacts/16561415006) (requires matching Qt 6.8.3 and VC++ runtime)
- [Linux designer](https://github.com/larbob1/Lards-Speedometer-/actions/runs/48855480535/artifacts/16560052947) (requires system Qt 6 Widgets)
- [Designer installation and usage guide](https://github.com/larbob1/Lards-Speedometer-/blob/Dev/designer/README.md)
- [Custom theme format](https://github.com/larbob1/Lards-Speedometer-/blob/Dev/docs/custom-themes.md)

## Source and license

Development source is available on the [Dev branch](https://github.com/larbob1/Lards-Speedometer-/tree/Dev). Stable releases will be published after compatibility and gameplay validation.

[MIT License](https://github.com/larbob1/Lards-Speedometer-/blob/Dev/LICENSE)
