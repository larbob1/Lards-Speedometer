#include "lards_speedo/layout.hpp"
#include "lards_speedo/designer.hpp"
#include "lards_speedo/session.hpp"
#include <iostream>
#include <string_view>
using namespace lards_speedo;
int main() {
    int failures=0;
    auto check=[&](bool ok,const char* msg){if(!ok){++failures;std::cerr<<msg<<'\n';}};
    check(make_layout(Display{}).count==0,"hidden layout empty");
    for(auto unit:{Unit::mph,Unit::kmh}) {
        for(auto theme:{Theme::digital_sport,Theme::classic_analog,Theme::minimal,Theme::vice_neon}) {
            const auto layout=make_layout({true,87,unit,theme});
            check(layout.count>0 && layout.count<layout.commands.size(),"bounded layout");
            bool speed=false, units=false;
            for(std::size_t i=0;i<layout.count;++i) {
                const auto& c=layout.commands[i];
                if(c.kind==Primitive::text) {
                    speed |= std::string_view(c.label.data())=="87";
                    units |= std::string_view(c.label.data())==unit_label(unit);
                }
                check(std::isfinite(c.x)&&std::isfinite(c.y)&&std::isfinite(c.a)&&std::isfinite(c.b)&&std::isfinite(c.c),"finite geometry");
            }
            check(speed && units,"correct speed and units in each theme");
            const auto zero=make_layout({true,0,unit,theme});
            const auto high=make_layout({true,3600,unit,theme});
            check(zero.count>0 && high.count<high.commands.size(),"extreme speeds");
            if(theme==Theme::minimal) check(layout.count==2,"minimal only two labels");
        }
    }
    for(auto theme:{Theme::digital_sport,Theme::classic_analog,Theme::minimal,Theme::vice_neon}){
        Designer designer;
        check(designer.use_template(theme),"load designer preset");
        CustomTheme imported;
        check(parse_custom_theme(designer.export_text(),imported),"exported preset parses");
        Session session;
        Settings settings;settings.theme=theme;
        for(auto unit:{Unit::mph,Unit::kmh}){
            settings.unit=unit;
            for(double speed:{0.0,0.44704,44.704,89.408,250.0,1000.0}){
                const auto now=Session::Time{};
                session.accept({speed,true,true},now);
                const auto runtime=session.frame(now,settings);
                const auto preview=designer.preview(speed,unit);
                const auto exported=make_custom_layout(make_display({speed,true,true},settings),imported);
                check(runtime.count==preview.count&&runtime.count==exported.count,"preset command counts match");
                for(std::size_t i=0;i<runtime.count;++i){
                    const auto same=[](const DrawCommand& a,const DrawCommand& b){
                        return a.kind==b.kind&&a.x==b.x&&a.y==b.y&&a.a==b.a&&a.b==b.b&&
                            a.c==b.c&&a.thickness==b.thickness&&a.rgba==b.rgba&&a.label==b.label;
                    };
                    check(same(runtime.commands[i],preview.commands[i]),"runtime matches designer preset");
                    check(same(runtime.commands[i],exported.commands[i]),"runtime matches exported preset");
                }
            }
        }
    }
    const Display invalid{true,87,Unit::mph,static_cast<Theme>(255)};
    const auto fallback=make_layout(invalid);
    const auto minimal=make_layout({true,87,Unit::mph,Theme::minimal});
    check(fallback.count==minimal.count&&fallback.commands[0].label==minimal.commands[0].label&&
        fallback.commands[0].a==minimal.commands[0].a,"unknown preset falls back to Minimal");
    return failures?1:0;
}
