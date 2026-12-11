#pragma once
#include "custom_theme.hpp"

namespace lards_speedo {
// Editable equivalents of the built-ins in the existing v1 format.
// No new layer kinds. Analog ticks use integer coordinates; Vice Neon uses
// a continuous bar because segmented threshold fills are not a v1 primitive.
inline bool builtin_template(Theme choice,CustomTheme& output) noexcept {
    CustomTheme t;
    constexpr std::uint32_t white=0xffffffffu,gray=0x77808cffu,
        cyan=0x39d9ffffu,pink=0xff80bdffu,dark=0x303945ffu,red=0xff5555ffu;
    const auto add=[&](LayerKind kind,int x,int y,int a,int b,int c,int d,std::uint32_t color){
        t.layers[t.count++]={kind,x,y,a,b,c,d,color,{}};
    };
    switch(choice){
    case Theme::digital_sport:
        add(LayerKind::arc,100,65,48,135,270,6,dark);
        add(LayerKind::sweep,100,65,48,135,270,6,cyan);
        add(LayerKind::speed,100,63,38,0,0,0,white);
        add(LayerKind::unit,100,87,12,0,0,0,gray);
        break;
    case Theme::classic_analog:
        add(LayerKind::arc,100,65,49,135,270,2,gray);
        for(int i=0;i<=10;++i){
            const double angle=(135+27*i)*3.14159265358979323846/180.0;
            const auto x=std::cos(angle),y=std::sin(angle);
            add(LayerKind::line,100+int(std::round(42*x)),65+int(std::round(42*y)),
                100+int(std::round(49*x)),65+int(std::round(49*y)),2,0,white);
        }
        add(LayerKind::needle,100,65,40,135,270,3,red);
        add(LayerKind::speed,100,95,20,0,0,0,white);
        add(LayerKind::unit,100,112,10,0,0,0,gray);
        break;
    case Theme::minimal:
        add(LayerKind::speed,100,60,50,0,0,0,white);
        add(LayerKind::unit,100,92,12,0,0,0,gray);
        break;
    case Theme::vice_neon:
        add(LayerKind::text,100,20,12,0,0,0,pink);
        std::copy_n("VICE CITY",9,t.layers[0].text.begin());
        add(LayerKind::speed,100,60,42,0,0,0,pink);
        add(LayerKind::unit,100,82,12,0,0,0,cyan);
        add(LayerKind::rectangle,23,97,151,7,0,0,dark);
        add(LayerKind::bar,23,97,151,7,0,0,cyan);
        break;
    default:return false;
    }
    if(!valid_custom_theme(t))return false;
    output=t;return true;
}
} // namespace lards_speedo
