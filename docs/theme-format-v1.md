# Custom theme format v1 (experimental)

Plain ASCII text, one record per line, up to 8192 bytes. Blank lines and full-line comments beginning with # are allowed. The first record must be version 1. An optional max_mph record before layers specifies a physical full-scale speed (10–1000 mph, default 200), converted automatically for km/h display.

Layers are drawn in listed order on a 200 x 120 logical canvas. Colors are exactly eight hexadecimal digits, RRGGBBAA. All geometry fields are integers. A theme must contain at least one speed layer, and cannot exceed 32 layers. Text is printable ASCII, 1–15 characters. A failed parse leaves the previous theme unchanged.

| Record | Arguments after type |
| --- | --- |
| speed | x y font_size color |
| unit | x y font_size color |
| text | x y font_size color label (rest of line) |
| rect | x y width height color |
| bar | x y width height color |
| line | x1 y1 x2 y2 thickness color |
| arc | x y radius start_degrees sweep_degrees thickness color |
| sweep | x y radius start_degrees sweep_degrees thickness color |
| needle | x y radius start_degrees sweep_degrees thickness color |

Coordinates must be within the logical canvas; rectangles must fit within it. Text size 6–80, radius 1–100, start angle -360–720, sweep 1–360, thickness 1–12. Screen angles increase clockwise from the right. Arcs, needles and text may extend beyond their anchor; both the editor and ImGui runtime clip drawing to the transformed logical canvas. Bar and sweep grow with speed, needle rotates with speed, all clamp at full scale. No external references or executable content.

See themes/custom-bar.speedo for an example. Parsing and draw-command generation are implemented independently of the game. Validated custom themes can now be activated or cleared through Bridge::set_custom_theme and Bridge::clear_custom_theme. Selection changes invalidate the cached layout even at the same speed. File loading, persistent selection and editor export are implemented. Actual in-game rendering and persistence still require host validation.

On case-sensitive filesystems, filenames differing only in letter case are excluded from selection. The selector reports the first conflicting pair, and the catalog exposes all conflicting names. Rename conflicts to unique portable names. The editor rejects an export that would introduce a case conflict in the destination directory.
