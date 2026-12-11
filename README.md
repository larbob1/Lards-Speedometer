# Lard's Speedo

A free, MIT-licensed, display-only GTA VI speedometer mod targeting Windows and Proton.

## Requirements
- Four selectable themes: Digital Sport, Classic Analog, Minimal, Vice Neon.
- MPH and km/h; hide when outside a vehicle or telemetry is unavailable.
- Read-only telemetry through a verified compatible interface. No gameplay, physics, save or original game file changes. Offline story mode only.
- Target less than 1% FPS impact; benchmark before claiming success. Sample telemetry at 20 Hz initially, cache static graphics and avoid per-frame allocations where practical. No network requirement.

## Development
`Dev` is the development branch; `main` is reserved for validated releases.

First build an independent speed conversion and display model with synthetic tests. Select the game adapter only after verifying the supported modding interface. Test rendering and performance on Windows and Proton before release.

## Status
Planning stage. No verified live telemetry integration or in-game performance measurements yet.
