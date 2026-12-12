# Custom speedometer design roadmap

Status: format, validation, runtime discovery, selection, persistence, editable templates and experimental designer implemented. Game adapter compiled; gameplay and performance validation pending.

## User-facing goals
- Retain four built-in presets and allow independent user-defined themes.
- Installing, running and importing themes into the mod never requires the designer or Qt. The mod directly discovers and validates downloaded .speedo files; users select them with F11. The designer is an optional creation/editing tool only.
- Create a theme from scratch or duplicate a preset; edit layers, sizes, positions, colors, opacity, labels, gauge ranges, tick marks, needles, arcs, bars, and numeric speed/unit displays.
- Allow optional local PNG artwork after a bounded, validated asset pipeline is implemented. No executable plugins, scripts, shaders, remote resources or game-memory access in themes.
- Provide an offline visual editor with simulated speed, live preview, undo/redo, import/export and a reset-to-default action. Prefer a standalone editor so it adds no gameplay-time overhead.
- Export a self-contained, versioned theme package for sharing; import into a dedicated mod-owned theme directory. Never write into original game files or saves.

## Implementation stages
1. Define a versioned declarative schema with a small set of primitive types and read-only speed bindings; support a bounded number of layers and finite numeric ranges. Reject unknown versions, malformed fields and external paths.
2. Compile validated themes into fixed-capacity drawing data outside the frame callback. Reuse the same renderer and caching for built-in and custom themes. No file or network I/O during rendering; enforce command and asset budgets.
3. Add synthetic tests for bindings, scaling, malformed imports, excessive layer counts, invalid numbers, and resource bounds. Keep the last known good theme if an import fails.
4. Develop the editor and preview independently of the game, using the same format and rendering semantics. Include visual controls for each supported element, with clear validation errors.
5. Add optional artwork only after decoding limits, path confinement and texture lifecycle are tested. Start with primitives and bundled fonts; evaluate custom fonts separately.
6. Benchmark custom and built-in themes under identical gameplay conditions. Target less than 1% FPS impact; no guarantee until measured. Reject or simplify themes exceeding budgets.

## Proposed initial bounds (subject to tests)
- 32 draw commands per frame, matching the current fixed-capacity layout; fail validation rather than truncate.
- No script expressions: use enumerated bindings such as speed value, unit label, normalized speed fraction and static text.
- Bounded UTF-8/ASCII labels according to renderer support, finite coordinates, explicit colors, constrained scale and gauge ranges.
- Version 1 editor can export primitive-only themes; image support is a later optional extension.
- Default to the Minimal built-in theme if no valid selection is available.

The preferences format stores custom filenames. Use a stem of 1–64 ASCII letters, digits, underscores or hyphens and the lowercase .speedo suffix; Windows reserved names are rejected. The editor validates this rule before exporting. The designer is optional and separately packaged. The four editable templates and runtime presets share one definition in the existing format. Vice Neon uses a continuous bar in both.