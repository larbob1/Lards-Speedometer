# Integration plan

The core and draw-command layout are independent of the host. An experimental adapter has compiled successfully; it is disabled by default and has not been tested in gameplay.

## Candidate interfaces (research, not a compatibility guarantee)
- jack/mod-sdk: https://git.gtahub.st/jack/mod-sdk/wiki — documents script-thread ticks and an existing overlay for Darner/LarpCity. Prefer documented host callbacks over a custom graphics hook.
- VISE: https://letilav0.github.io/VISE/ — documents a versioned native SDK. Check exact game and host build before choosing a backend. The adapter may require a newer language standard than the C++17 core.

## Adapter acceptance criteria
- Identify exact game/host versions and license terms; do not assume native signatures from prior GTA versions.
- Query current player vehicle and speed magnitude using documented read-only calls on the appropriate thread. No gameplay writes, custom executable patches, save access, network or input interception. Offline only.
- Hide on invalid or stale telemetry, on foot, or unsupported host; fail closed. No guessing offsets.
- Sample around 20 Hz using a monotonic clock and render via an existing supported overlay; do not create a new swap chain unless separately evaluated.
- Layout coordinates use a 200 x 120 logical canvas. Text x/y are center anchors; rectangles use top-left and width/height; lines use endpoints; arcs use center, radius and start/end degrees in screen coordinates. RGBA is packed high byte red, low byte alpha.
- Keep allocation, logging and resource creation off the steady-state render path. Rebuild layout only when display data changes.
- Run controlled baseline/overlay-on comparisons on the same scene, with frame generation state held constant. Report median FPS, frame-time percentiles and uncertainty. Target <1% FPS reduction and <0.2 ms render overhead; neither is verified yet.

## Designer-independent runtime acceptance gate
- Build and package the mod without SPEEDO_BUILD_DESIGNER or Qt; verify runtime binaries have no Qt dependency.
- Built-in presets work with no theme directory or designer installed.
- Users can place a .speedo file in a mod-owned themes directory and select it using the F11 theme selector. Refresh the catalog before opening the selector on a control thread; this must be independent of the designer; no external app or network service is needed.
- Discover and parse bounded files on a control path, not the render callback. Reject malformed files and unsafe paths, retain the current valid theme on failure, and provide a built-in fallback when a saved custom theme is missing.
- Persist the selected theme and reload on startup; no original game files or saves are changed.
- Test the entire flow on a clean installation without the designer, including restart, invalid import, switching back to a built-in preset, Windows and Proton. Ship the designer separately.

## Keyboard integration
Use verified host key callbacks and overlay rendering only. F4 toggles position mode; arrows move by one percentage point per event (host repeats may be rate-limited). F11 toggles the selector; arrows highlight, Enter confirms, Escape closes. Ignore F4/F11 repeat events. Save changed position on the second F4 press, opening F11 or focus loss; save confirmed theme selection. Never save every movement event. Do not poll global keyboard state or install new hooks. Keep existing unit, size and opacity options in the config file. Publish position and list snapshots to the render thread without filesystem I/O. Built-ins have display names; custom themes use exact filenames. Test conflicts with normal host key bindings. ModLard support is not required.

The F11 overlay model now publishes an owning snapshot of at most eight visible rows via UiMailbox. The render thread retains its previous complete snapshot on lock contention; closed selectors issue no draw commands. The host ImGui sink fits full filenames to the panel. Host callback registration code and ImGui compilation are complete; real host behavior and gameplay validation are outstanding.

## Runtime composition and host key conflict
Runtime now composes configuration loading, theme catalog refresh on F11, control events, deferred-on-exit position saving, UI snapshots and script telemetry. Its synthetic end-to-end tests are registered in CTest. Initialize before callbacks and stop/drain them before destruction. The host must keep control-thread ownership and invoke flush after focus loss on orderly shutdown.

The public modsdk API 1.6 README (main commit 807f4fe, reviewed 2026-12-11) explicitly lists Darner F1-F3 as reserved. Do not claim these keys, override host controls or install global input hooks. The owner approved F4 for positioning and F11 for theme selection, replacing the original bindings. Confirm both keys are available in the exact LarpCity host through its supported API before enabling the adapter; neither binding is yet verified in gameplay. The SDK README is https://git.gtahub.st/jack/mod-sdk . Compilation against the pinned SDK package succeeded; target LarpCity compatibility remains unverified.

## Read-only native telemetry candidate
Reviewed ModSDK 1.6 public ABI and source on 2026-12-11. The SDK release notes for v1.6.0-beta.1 (b997e06) report loader/overlay testing on LarpCity 1.2.4 and game build 1794606036, not LarpCity 1.3.1. F4 and F11 are not in that release's reserved-key lists. The key-claim callback is press-only. The owner approved a press-to-move / press-to-save toggle, removing the requirement for F4 release events. Confirm discrete press versus repeat behavior, supported modal arrow-key handling and focus/lifecycle notifications before enabling the host adapter. Do not add a global input hook.

The checked NativeSpeed reader resolves PLAYER_PED_ID, GET_VEHICLE_PED_IS_USING and GET_ENTITY_SPEED by name, validates cell counts before use, preserves both cells of entity handles, and hides on failures or invalid speed. It uses the SDK's documented vehicle lookup (which may include the entry animation); verify that transition behavior in game. ModSdkSpeed adapts the public C ABI without hardcoded addresses. Mock tests passed and the DLL entry point compiled against the pinned SDK package. Actual native calls in the host remain unverified.

Sources: https://git.gtahub.st/jack/mod-sdk/releases ; https://git.gtahub.st/jack/mod-sdk/src/branch/main/include/modsdk/modsdk.h ; public native.hpp and game/player.hpp, game/entity.hpp in the same repository. The released SDK package and current source have not been established as byte-identical. Exact SDK artifact compilation, callback registration and in-game tests are required before release.

## Experimental DLL candidate
The opt-in Windows x64 target SPEEDO_BUILD_MOD now uses the SDK CMake package, host ImGui, a build-pinned manifest (disabled by default), read-only native adapter and documented key/tick/draw callbacks. F4/F11 claims are discrete presses; modal navigation uses the host ImGui capture facility, not permanent arrow-key claims. Presentation callbacks enqueue bounded input; script ticks apply changes and perform explicit configuration I/O, never the render callback. The capture is released if ticks stop or ImGui reports focus loss. The initial candidate deliberately omits hot unload; disabling requires restart. Verify capture release, key conflicts, partial registration cleanup, focus handling, pause/loading transitions and frame-time spikes from explicit disk operations in the actual host. Do not distribute as a working mod until these gates pass.

The experimental CI workflow fetches the publisher's v1.6.0-beta.1 SDK, checks SHA-256 092d563f89aca1d01b6f97cc59331467a46e577962ac125edb9b5777c2748d4a before configuring, and builds without Qt. It does not deploy to a game installation or publish a release. Source references: https://git.gtahub.st/jack/mod-sdk/wiki/Getting-Started ; https://git.gtahub.st/jack/mod-sdk/wiki/Overlay-Keys-and-Hooks ; https://git.gtahub.st/jack/mod-sdk/wiki/Loading-Unloading-and-Threads ; https://git.gtahub.st/jack/mod-sdk/releases . The binary archive has not been independently inspected here. CI and real host verification remain mandatory.

## First successful build
CI run 48841487822 built LardsSpeedo.dll at commit dfa17daf65afae12a50ec849841f5dda056ce7c4; DLL SHA-256 7930ce8820e5290227cd61dc4b53d5709dec85f1c7c354cdc2c0cee3871487d0. The original job retained only its log. The updated workflow stages only the mod DLL, manifest, example config and theme, license, build metadata and validation checklist, generates hashes and uploads a 14-day experimental CI artifact. Packaging passed in run 48842856095. See experimental-validation.md. No game deployment or stable release has occurred.

## Input recovery hardening
Focus loss now uses an out-of-band reset flag in InputQueue: a full event ring cannot prevent the reset, and stale queued navigation/toggles are discarded. Escape is an emergency exit from either modal state; leaving movement saves any changed position. The requested F4/F11 bindings remain unchanged. These defensive changes passed the experimental DLL build and core CI at run 48843372533 and 48843372549; host tests remain outstanding. The previous package at run 48842856095 is compiled and uploaded, but predates these fixes. The public SDK pages were not accessible during this review, so host-level capture semantics and partial registration/unload cleanup remain unverified.

## Synthetic core performance baseline (2026-12-11)
Run 48847322743, commit 94007a5747958e39541147d12c985f467becd067, Ubuntu 24.04 / GCC 13.3 release build. Five trials of 200,000 synthetic frames per mode, median nanoseconds per frame: hidden 12.2; Minimal 38.6; Digital Sport 47.9; Classic Analog 117.2; Vice Neon 139.1; 32-layer custom 259.5. The sink counts/checksums drawing commands only. This excludes native queries, ImGui geometry/text work, GPU, disk I/O during explicit settings actions, real scheduling and frame-rate effects. No actual gameplay performance claim follows from these results.

## Binary/package audit
Run 48848228457 at c726e0b95bb517d09c2c17fbfd35f815c49aab70 passed x64 PE, export, dependency and extracted-archive checks. Direct imports are imgui.dll and KERNEL32.dll; exported names are modsdk_mod_api and modsdk_mod_load. The complete artifact identity and handoff are in experimental-validation.md. This audit does not demonstrate successful loading inside the target host. Public SDK documentation remained inaccessible in this audit; do not infer runtime compatibility from compilation alone.

## Adapter extent and concurrency checks
The input queue now accepts multiple callback producers with bounded nonblocking insertion and fail-closed reset on contention or overflow. Core Windows and Linux jobs at run 48849402989 passed the concurrent-producer tests. Subsequent recovery changes inhibit input until the reset handler finishes and the presentation thread sees a closed UI, and reject duplicate initialization. These changes await fresh DLL and test evidence. The adapter now guards each used SDK API member's advertised extent, including version fields, optional logging, native calls and the host/build identifiers, instead of assuming field ordering. The pinned header determines all offsets; no new native functions or game addresses are introduced. The public SDK lifecycle, overlay and tagged-header URLs were checked again and were inaccessible. Capture result semantics, callback teardown after a refused registration, and actual host compatibility remain unresolved; no hot reload or forced compatibility is authorized.
