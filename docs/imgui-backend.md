# ImGui drawing backend

The backend uses the host's existing foreground draw list. It draws lines, rectangles, bounded arcs and centered text using the common render dispatcher, and does not open an interactive window, capture input, create a graphics device or add hooks.

The host must supply its matching ImGui headers and DLL/import library. Do not bundle a separate ImGui implementation. The SDK documents overlay callbacks on the presentation thread; keep game queries on the script thread.

Compile-only compatibility check with the exact host header directory:

    cmake -S . -B build -DSPEEDO_IMGUI_INCLUDE_DIR=/path/to/sdk/imgui
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

This checks header compatibility, not runtime behavior. Default CI still runs without external dependencies. The final adapter must use the host SDK package and register callbacks only after compatibility checks. See https://git.gtahub.st/jack/mod-sdk/wiki/Overlay-Keys-and-Hooks and https://github.com/ocornut/imgui/wiki/Draw-List.

No gameplay writes are required. Exact SDK version, native speed query, loader lifecycle, and Proton rendering remain unverified. Do not install this incomplete source as a playable mod.
