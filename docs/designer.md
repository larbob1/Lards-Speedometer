# Lard's Speedo Designer

The standalone editor model is implemented in C++17. It is separate from the runtime, uses the shared theme format and draw-command generator, and has no dependency on the game.

Current model features:
- Create a valid starter design; import or replace a theme.
- Add, edit, delete and reorder layers, set gauge range.
- Validate every edit before publishing it; preserve prior state on invalid edits.
- Bounded 32-step undo and redo history. A new edit clears redo.
- Preview simulated speed in either unit using the exact runtime layout generator.
- Export a portable .speedo document.

## Optional tool only

The designer is exclusively for creating and editing themes. Players who use built-in designs or import downloaded .speedo files must not need to install, launch or configure it. The mod owns theme discovery, validation, selection and persistence independently. Ship the designer as a separate optional download, never as a runtime dependency.

## Experimental Qt 6 frontend

The optional desktop frontend now has a layer list, properties inspector, color dialog, clipped canvas, selected-layer anchor dragging, range controls, undo/redo and simulated speed. Dragging the selected anchor commits one edit on release. Import uses a bounded read; export uses QSaveFile without direct-write fallback. Qt is not a dependency of the game runtime.

Build with Qt 6 Widgets development headers installed:

    cmake -S . -B build -DSPEEDO_BUILD_DESIGNER=ON
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

Linux CI includes an offscreen startup/paint smoke test. Windows GUI compilation and staged startup have CI coverage. Native file-picker, display scaling and interactive accessibility checks remain pending. Preview fonts may differ from the eventual host ImGui font. Four editable templates are available. PNG assets and custom font families remain unsupported. The editor exports data-only .speedo files, not a playable mod.

Applied and pending edits trigger an Export, Discard or Cancel prompt before closing or replacing a design. Export and layer changes apply valid pending property and gauge-range edits. Invalid edits retain the inspector values and explain the relevant bounds. Undo and Redo discard pending inspector values and operate on committed history.
