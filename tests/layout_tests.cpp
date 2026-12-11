#include "lards_speedo/layout.hpp"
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
    return failures?1:0;
}
