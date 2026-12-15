#include "lards_speedo/preferences.hpp"
#include <iostream>
#include <limits>

using namespace lards_speedo;
int main(){
    int failures=0;
    auto check=[&](bool ok,const char* msg){if(!ok){++failures;std::cerr<<msg<<'\n';}};
    Preferences p;
    p.display={Unit::kmh,Theme::vice_neon,false};
    p.x_percent=100;p.y_percent=100;p.scale_percent=150;p.opacity_percent=50;
    const auto saved=serialize_preferences(p);
    Preferences q;
    check(parse_preferences(saved,q),"round trip parses");
    check(serialize_preferences(q)==saved,"round trip preserves all values");
    for(auto theme:{Theme::minimal,Theme::classic_analog,Theme::digital_sport,Theme::vice_neon}){
        p.display.theme=theme;
        check(parse_preferences(serialize_preferences(p),q)&&q.display.theme==theme,"theme round trip");
    }
    check(parse_preferences(std::string("\xEF\xBB\xBF")+saved,q)&&serialize_preferences(q)==saved,"leading UTF-8 BOM accepted");
    const auto prior=serialize_preferences(q);
    check(!parse_preferences("version=1\n\xEF\xBB\xBFunit=mph",q)&&serialize_preferences(q)==prior,"interior BOM rejected transactionally");
    check(!parse_preferences(std::string("\xEF\xBB\xBF")+std::string(4094,'x'),q),"BOM counts toward byte budget");
    for(auto invalid:{"","version=2","version=1\nunit=bad","version=1\nscale_percent=0",
        "version=1\nopacity_percent=101","version=1\nx_percent=-1","version=1\nx_percent=99999999999999",
        "version=1\nunit=mph\nunit=kmh","version=1\nunknown=1","version=1\nx_percent=1x"}){
        check(!parse_preferences(invalid,q),"invalid config rejected");
        check(serialize_preferences(q)==prior,"failure preserves previous state");
    }
    check(!parse_preferences(std::string(4097,'x'),q),"oversized rejected");
    check(parse_preferences("# comment\r\n version = 1 \r\n",q),"whitespace and CRLF");
    check(q.display.theme==Theme::minimal && q.scale_percent==100,"defaults");
    const auto v=viewport_for(p,1920,1080);
    check(v.x==1620 && v.y==900 && v.scale==1.5f && v.opacity==0.5f,"bottom-right positioning");
    const auto tiny=viewport_for(p,100,60);
    check(tiny.x==0 && tiny.y==0 && tiny.scale==0.5f,"small display fit");
    check(viewport_for(p,0,1080).opacity==0,"invalid dimensions hidden");
    check(viewport_for(p,std::numeric_limits<float>::infinity(),1080).opacity==0,"nonfinite dimensions hidden");
    const auto huge=viewport_for(p,std::numeric_limits<float>::max(),std::numeric_limits<float>::max());
    check(std::isfinite(huge.x)&&std::isfinite(huge.y),"finite dimensions cannot overflow viewport anchors");
    p.scale_percent=201;
    check(serialize_preferences(p).empty(),"invalid serialization");
    return failures?1:0;
}
