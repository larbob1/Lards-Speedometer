# Lard's Speedo Designer

Create and edit custom speedometers without launching GTA VI. The designer is optional and is not needed to use the mod.

## Features
- Drag and edit layers, colors, sizes and gauge ranges.
- Add text, speed readings, needles, arcs, lines and bars.
- Live preview with simulated speed and MPH/km/h.
- Undo, redo, reset, import and export `.speedo` files.

## Install
A standalone download is not available yet. To build from source, install Qt 6 Widgets, CMake 3.20+ and a C++ compiler, then run from the repository root:

```sh
cmake -S . -B build -DSPEEDO_BUILD_DESIGNER=ON
cmake --build build --config Release --target speedo_designer
```

Open the resulting `speedo_designer` application in the build folder (or its Release subfolder).

## Create or import
1. Start with a new design or click Import to open a `.speedo` file.
2. Edit layers and preview your design.
3. Click Export to save a `.speedo` file.
4. Copy it to the mod's `themes` folder and select it with F11.

[Back to the mod](../README.md) · [Theme format](../docs/custom-themes.md)

Linux startup tested; Windows packaging and gameplay validation pending.
