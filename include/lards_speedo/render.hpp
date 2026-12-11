#pragma once
#include "layout.hpp"

namespace lards_speedo {
struct Viewport {
    float x=0, y=0, scale=1, opacity=1;
};
// A backend supplies these four drawing functions; this dispatcher performs
// no allocation, input capture or game queries. Coordinates are screen pixels.
template<class Sink>
void render(const Layout& layout, const Viewport& v, Sink& sink) {
    if (!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.scale)||
        !std::isfinite(v.opacity)||v.scale<=0||v.scale>10||v.opacity<=0) return;
    const float alpha=std::min(1.0f,v.opacity);
    for(std::size_t i=0;i<std::min(layout.count,layout.commands.size());++i) {
        const auto& c=layout.commands[i];
        const auto color=(c.rgba&0xffffff00u)|static_cast<std::uint32_t>(std::round((c.rgba&255u)*alpha));
        const float x=v.x+c.x*v.scale, y=v.y+c.y*v.scale;
        switch(c.kind) {
            case Primitive::line: sink.line(x,y,v.x+c.a*v.scale,v.y+c.b*v.scale,c.thickness*v.scale,color); break;
            case Primitive::rectangle: sink.rectangle(x,y,c.a*v.scale,c.b*v.scale,color); break;
            case Primitive::arc: sink.arc(x,y,c.a*v.scale,c.b,c.c,c.thickness*v.scale,color); break;
            case Primitive::text: sink.text(x,y,c.a*v.scale,color,c.label.data()); break;
        }
    }
}
} // namespace lards_speedo
