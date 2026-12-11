#include "lards_speedo/imgui_sink.hpp"
// Compile with the actual host-provided ImGui headers. No standalone context or
// second ImGui library is linked here. Runtime validation requires the host.
void compile_imgui_backend(const lards_speedo::Layout& layout) {
    lards_speedo::draw_imgui(layout,{});
    lards_speedo::draw_selector_imgui(lards_speedo::UiSnapshot{},1920,1080);
}
