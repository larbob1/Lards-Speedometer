# Frozen release scope

Owner direction: do not add new features. Finish, test and release the existing agreed scope. No feature expansion without explicit owner approval.

## Main mod (priority)
- C++ core; four built-in speedometers; MPH/km/h; position, size, opacity; hide on foot or unavailable telemetry.
- Custom data-only themes, direct discovery/import and selection, persisted settings and fallback. No designer or Qt dependency.
- Complete the minimal F4/F11 keyboard controls, live read-only vehicle telemetry, host-owned overlay, DLL/manifest, Windows/Proton validation, performance measurement and installation. ModLard integration is explicitly out of scope.
- No gameplay changes, original game file/save changes, network dependency or extra graphics hooks.

## Controls (owner-directed)
- Press F4 to enter movement mode; use arrows to position the speedometer; press F4 again to save and exit. Opening F11 or losing focus also finishes an active move. Ignore repeated F4/F11 events.
- Press F11 to open a simple list of four built-ins and discovered custom themes; show custom filenames exactly. Up/down highlights, Enter confirms, F11/Escape closes. Save selection on confirmation.
- No general settings menu. Existing unit, size, opacity and enabled options remain configurable through speedo.conf. No new features.
- Refresh the catalog before opening F11 on a control thread; render only a bounded visible portion of the list. Host-specific keyboard and overlay integration still needs verification. Avoid global input hooks and exit movement mode on focus loss.

## Optional designer (after playable mod)
- Finish and verify the already planned graphical editor, drag, layers, color/geometry, preview, undo/redo, import/export, built-in templates and separate packaging.
- Previously discussed PNG artwork and custom fonts remain deferred until the playable mod and primitive-only editor are verified. Do not expand scope or add new asset capabilities in this cycle.

## Verified baseline
Commit 70db9a1c59e498d114a208317c93f00f013cdebd: GitHub Actions run 48834747982 passed Windows core, Linux core and Linux designer smoke test. This is not an in-game test.

## Integration decisions
The modsdk 1.6 documentation describes host menu/overlay APIs, script-thread natives, and separate interface/render threads. Keep stable filename IDs in speedo.conf rather than relying on persistent numeric indices of a changing theme list. Settings UI must publish requests; disk scanning/saving and native calls must not occur in overlay draw callbacks. Use one authoritative configuration rather than two competing persisted selections. Verify exact released headers and compatibility before enabling the adapter.
References:
- https://git.gtahub.st/jack/mod-sdk/wiki/Loading-Unloading-and-Threads
- https://git.gtahub.st/jack/mod-sdk/wiki/Pause-Menu-Settings-and-Config
- https://git.gtahub.st/jack/mod-sdk/wiki/Game-Layer
- https://git.gtahub.st/jack/mod-sdk/wiki/Overlay-Keys-and-Hooks
