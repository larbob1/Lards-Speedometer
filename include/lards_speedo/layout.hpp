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
// No allocation, I/O, game calls or dynamic graphics resources.
inline Layout make_layout(const Display& d) noexcept {
    Layout out{};
    if (!d.visible) return out;
    constexpr std::uint32_t white=0xffffffffu, gray=0x77808cffu, cyan=0x39d9ffffu,
        pink=0xff80bdffu, dark=0x303945ffu, red=0xff5555ffu;
    constexpr float pi=3.14159265358979323846f;
    // Same physical full-scale speed in both units (200 mph or about 322 km/h).
    const float max_speed=d.unit==Unit::kmh?322.0f:200.0f;
    const float fraction=std::min(1.0f, static_cast<float>(d.speed)/max_speed);
    std::array<char, 16> digits{};
    const auto result=std::to_chars(digits.data(),digits.data()+digits.size()-1,d.speed);
    const std::string_view number(digits.data(),static_cast<std::size_t>(result.ptr-digits.data()));
    switch(d.theme) {
    case Theme::digital_sport:
        arc(out,48,135,405,6,dark);
        if(fraction>0) arc(out,48,135,135+270*fraction,6,cyan);
        label(out,100,63,38,white,number);
        label(out,100,87,12,gray,unit_label(d.unit));
        break;
    case Theme::classic_analog:
        arc(out,49,135,405,2,gray);
        for(int i=0;i<=10;++i) {
            const float angle=(135+27*i)*pi/180;
            const float x=std::cos(angle), y=std::sin(angle);
            line(out,100+42*x,65+42*y,100+49*x,65+49*y,2,white);
        }
        {
            const float angle=(135+270*fraction)*pi/180;
            line(out,100,65,100+40*std::cos(angle),65+40*std::sin(angle),3,red);
        }
        label(out,100,95,20,white,number);
        label(out,100,112,10,gray,unit_label(d.unit));
        break;
    case Theme::vice_neon:
        label(out,100,20,12,pink,"VICE CITY");
        label(out,100,60,42,pink,number);
        label(out,100,82,12,cyan,unit_label(d.unit));
        for(int i=0;i<14;++i) {
            const auto color=(static_cast<float>(i+1)/14<=fraction)?cyan:dark;
            out.add({Primitive::rectangle,23+11.0f*i,97,8,7,0,1,color,{}});
        }
        break;
    case Theme::minimal:
    default:
        label(out,100,60,50,white,number);
        label(out,100,92,12,gray,unit_label(d.unit));
        break;
    }
    return out;
}
} // namespace lards_speedo
