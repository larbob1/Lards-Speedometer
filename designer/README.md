# Lard's Speedo Designer

Create and edit custom speedometers without launching GTA VI. The designer is optional and is not needed to use the mod.

## Features
- Start with any of the four editable built-in templates.
- Drag and edit layers, colors, sizes and gauge ranges.
- Add text, speed readings, needles, arcs, lines and bars.
- Live preview with simulated speed and MPH/km/h.
- Undo, redo, reset, import and export `.speedo` files.

## Install
Linux: once the Designer checks and packages workflow passes, download its Linux artifact from [GitHub Actions](https://github.com/larbob1/Lards-Speedometer-/actions), extract it and launch `speedo_designer`. Install your distribution's Qt 6 Widgets runtime first. The build targets Ubuntu 24.04 x86_64; other distributions need a compatible runtime.

Windows package pending. To build from source, install Qt 6 Widgets, CMake 3.20+ and a C++ compiler, then run from the repository root:

```sh
cmake -S . -B build -DSPEEDO_BUILD_DESIGNER=ON
cmake --build build --config Release --target speedo_designer
```

Open the resulting `speedo_designer` application in the build folder (or its Release subfolder).

## Create or import
1. Click New, choose a template and click Use template, or click Import to open a `.speedo` file.
2. Edit layers and preview your design.
3. Click Export to save a `.speedo` file (for example, `My-Speedometer.speedo`). Use letters, numbers, hyphens or underscores in its name.
4. Copy it to the mod's `themes` folder and select it with F11.

[Back to the mod](../README.md) · [Theme format](../docs/custom-themes.md)

Linux startup and packaging tested; Windows deployment and new templates await CI. The editable Vice Neon template uses a continuous bar instead of segmented lights. No stable designer release yet.
