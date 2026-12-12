# Lard's Speedo Designer — Web

Create custom speedometers directly in your browser, without installing an application or opening the game.

**Availability:** The browser edition has passed compilation and startup tests in Chromium and Firefox. It has not been published yet.

## Using the designer

1. Choose a built-in template or start a new design.
2. Add, reorder and customize layers.
3. Adjust the simulated speed and preview MPH or km/h.
4. Export a `.speedo` file with a compatible filename, such as `My-Speedometer.speedo`.
5. To use it with Lard's Speedo, copy the exported file into the mod's themes directory and select it with F11.

Import an existing `.speedo` file to edit it. The editor supports undo and redo. All editing and file handling take place in your browser. Confirm downloaded files before discarding work.

No account, game files or desktop Qt installation is required for the web edition.

## Website

Planned address: https://larbob1.github.io/Lards-Speedometer/

The website will be linked from the main project README after deployment is verified.

## Development

See [build and release notes](DEVELOPMENT.md) for the WebAssembly toolchain, CI checks, known limitations and publication requirements.

## License

The project uses [GPL-3.0-only](../LICENSE) for new versions. The browser distribution will include the applicable source and third-party notices once reviewed.
