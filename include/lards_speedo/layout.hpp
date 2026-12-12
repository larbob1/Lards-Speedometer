#pragma once
#include "builtin_templates.hpp"

namespace lards_speedo {
// Shared preset data keeps runtime geometry identical to editable templates.
// Initialization uses fixed storage; subsequent calls perform no I/O or allocation.
inline Layout make_layout(const Display& display) noexcept {
    if(!display.visible)return {};
    static const std::array<CustomTheme,4> presets=[]{
        std::array<CustomTheme,4> result{};
        constexpr std::array<Theme,4> choices={
            Theme::digital_sport,Theme::classic_analog,Theme::minimal,Theme::vice_neon
        };
        for(std::size_t i=0;i<choices.size();++i)builtin_template(choices[i],result[i]);
        return result;
    }();
    auto index=static_cast<std::size_t>(display.theme);
    if(index>=presets.size())index=static_cast<std::size_t>(Theme::minimal);
    return make_custom_layout(display,presets[index]);
}
} // namespace lards_speedo
