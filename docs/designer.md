# Lard's Speedo Designer

The standalone editor model is implemented in C++17. It is separate from the runtime, uses the shared theme format and draw-command generator, and has no dependency on the game.

Current model features:
- Create a valid starter design; import or replace a theme.
- Add, edit, delete and reorder layers, set gauge range.
- Validate every edit before publishing it; preserve prior state on invalid edits.
- Bounded 32-step undo and redo history. A new edit clears redo.
- Preview simulated speed in either unit using the exact runtime layout generator.
- Export a portable .speedo document.

Next: choose and build the desktop frontend. Keep selection state and pointer interaction in the frontend; commit a drag as one edit at pointer release. Provide layer list, inspector, clipped canvas, color/opacity controls, simulated speed slider, and explicit file dialogs. Do not include the editor in the runtime module. Import/export file path policy and atomic replacement are still needed.

This is an editor model, not an installable GUI or a playable mod.
