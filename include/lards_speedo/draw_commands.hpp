#pragma once
#include "core.hpp"
#include <array>
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstddef>

namespace lards_speedo {
enum class Primitive : std::uint8_t { line, rectangle, arc, text };
// All positions use a 200 x 120 logical canvas; arcs use center, radius, start/end degrees.
// Colors are packed RGBA. Text commands own their short ASCII label.
struct DrawCommand {
    Primitive kind{};
    float x{}, y{}, a{}, b{}, c{}, thickness{1};
    std::uint32_t rgba{};
    std::array<char, 16> label{};
};
struct Layout {
    std::array<DrawCommand, 32> commands{};
    std::size_t count{};
    void add(DrawCommand command) noexcept {
        if (count < commands.size()) commands[count++] = command;
    }
};
inline void label(Layout& out, float x, float y, float size, std::uint32_t color, std::string_view value) noexcept {
    DrawCommand cmd{Primitive::text,x,y,size,0,0,1,color,{}};
    const auto n = std::min(value.size(), cmd.label.size()-1);
    std::copy_n(value.begin(), n, cmd.label.begin());
    out.add(cmd);
}
inline void arc(Layout& out, float radius, float start, float end, float width, std::uint32_t color) noexcept {
    out.add({Primitive::arc,100,65,radius,start,end,width,color,{}});
}
inline void line(Layout& out, float x, float y, float x2, float y2, float width, std::uint32_t color) noexcept {
    out.add({Primitive::line,x,y,x2,y2,0,width,color,{}});
}
} // namespace lards_speedo
