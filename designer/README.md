# Lard's Speedo Designer

Create and edit custom speedometers without launching GTA VI. The designer is optional and is not needed to use the mod.

## Features
- Start with any of the four editable built-in templates.
- Drag and edit layers, colors, sizes and gauge ranges.
- Add text, speed readings, needles, arcs, lines and bars.
- Live preview with simulated speed and MPH/km/h.
- Undo, redo, reset, import and export `.speedo` files.

## Install
The [historical Windows/Linux packaging run](https://github.com/larbob1/Lards-Speedometer/actions/runs/48847664951) records experimental build evidence, not a guaranteed active download. CI artifacts expire and may require GitHub sign-in. New binary distribution is on hold; build from source using the instructions below. [GitHub Actions](https://github.com/larbob1/Lards-Speedometer/actions) lists validation runs.

- Linux: install your distribution's Qt 6 Widgets runtime, then launch `speedo_designer` (built on Ubuntu 24.04 x86_64).
- Windows: the executable-only package requires a separately installed Qt 6.8.3 MSVC 2022 x64 kit and compatible VC++ x64 runtime. From the Qt kit's command prompt, run `windeployqt --release --no-translations --no-compiler-runtime speedo_designer.exe` in the extracted folder, then launch the EXE. The executable-only package passed CI; no bundled Qt runtime is provided.

To build from source, install Qt 6 Widgets, CMake 3.20+ and a compiler supporting the installed Qt version. The shared mod core requires C++17; Linux designer CI currently selects C++23 for its system Qt build. Run from the repository root:

```sh
cmake -S . -B build -DSPEEDO_BUILD_DESIGNER=ON -DCMAKE_CXX_STANDARD=23
cmake --build build --config Release --target speedo_designer
```

Open the resulting `speedo_designer` application in the build folder (or its Release subfolder).

## Create or import
1. Click New, choose a template and click Use template, or click Import to open a `.speedo` file.
2. Edit layers and preview your design. Apply properties commits the inspector. Export and switching layers also apply valid pending edits. Correct invalid fields using the displayed constraints.
3. Click Export to save a `.speedo` file (for example, `My-Speedometer.speedo`). Use letters, numbers, hyphens or underscores in its name.
4. Export, Discard or Cancel when prompted before closing, New, Import or Use template. Canceled or failed exports retain the unsaved state. Undo and Redo discard pending fields and operate on applied edits.
5. Copy it to the mod's `themes` folder and select it with F11.

[Back to the mod](../README.md) · [Theme format](../docs/custom-themes.md)

Linux packaging, Windows staged startup and template/export tests passed. The designer and mod share preset geometry, including Vice Neon's continuous bar. No stable designer release yet.

## License

New project versions use GPL-3.0-only. See the [license](../LICENSE) and [licensing policy](../NOTICE.md). Earlier MIT builds retain their original license. New downloadable binaries remain gated on dependency and corresponding-source review.
