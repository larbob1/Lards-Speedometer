#include "lards_speedo/custom_theme.hpp"
#include <iostream>
#include <string>

using namespace lards_speedo;
int main(){
    int failures=0;
    auto check=[&](bool ok,const char* msg){if(!ok){++failures;std::cerr<<msg<<'\n';}};
    const std::string input="version 1\nmax_mph 100\nrect 20 90 160 8 303945ff\nbar 20 90 160 8 39d9ffff\n"
        "arc 100 60 50 135 270 ffffffff\nsweep 100 60 50 135 270 39d9ffff\n"
        "needle 100 60 40 135 270 ff5555ff\n";
    // Arc, sweep and needle also require thickness before the color.
    CustomTheme t;
    check(!parse_custom_theme(input,t),"missing thickness rejected");
    const std::string good="version 1\nmax_mph 100\nrect 20 90 160 8 303945ff\nbar 20 90 160 8 39d9ffff\n"
        "arc 100 60 50 135 270 2 ffffffff\nsweep 100 60 50 135 270 4 39d9ffff\n"
        "needle 100 60 40 135 270 2 ff5555ff\nline 10 10 20 20 1 ffffffff\n"
        "text 100 10 12 ffffffff MY GAUGE\nspeed 100 50 40 ffffffff\nunit 100 75 12 ffffffff\n";
    check(parse_custom_theme(good,t)&&t.count==9,"all layer kinds parsed");
    check(parse_custom_theme(std::string("\xEF\xBB\xBF")+good,t)&&t.count==9,"leading UTF-8 BOM accepted");
    check(!parse_custom_theme("version 1\n\xEF\xBB\xBFspeed 100 50 40 ffffffff\n",t)&&t.count==9,"interior BOM rejected transactionally");
    check(!parse_custom_theme(std::string("\xEF\xBB\xBF")+std::string(8190,'x'),t),"BOM counts toward byte budget");
    auto mid=make_custom_layout({true,50,Unit::mph,Theme::minimal},t);
    check(mid.count==9,"nine draw commands");
    check(mid.commands[1].a==80,"half width bar");
    check(mid.commands[3].c==270,"half sweep");
    check(std::string_view(mid.commands[6].label.data())=="MY GAUGE","static label");
    check(std::string_view(mid.commands[7].label.data())=="50","speed binding");
    check(std::string_view(mid.commands[8].label.data())=="MPH","unit binding");
    auto metric=make_custom_layout({true,80,Unit::kmh,Theme::minimal},t);
    check(std::abs(metric.commands[1].a-79.5355f)<0.1f,"physical range in metric");
    check(std::string_view(metric.commands[8].label.data())=="km/h","metric label");
    check(make_custom_layout({true,0,Unit::mph,Theme::minimal},t).count==7,"zero hides dynamic fill");
    auto max=make_custom_layout({true,999,Unit::mph,Theme::minimal},t);
    check(max.commands[1].a==160,"fill clamped");
    check(make_custom_layout({},t).count==0,"hidden display");
    for(auto bad:{"","version 2","version 1\nversion 1","version 1\nmax_mph 0",
        "version 1\nunit 100 50 12 ffffffff","version 1\nspeed 201 60 20 ffffffff",
        "version 1\nspeed 100 60 20 ffffff","version 1\nspeed 100 60 20 ffffffff extra",
        "version 1\nspeed 100 60 20 ffffffff\ntext 100 60 12 ffffffff too-long-label-123",
        "version 1\nspeed 100 60 20 ffffffff\nrect 190 110 20 20 ffffffff",
        "version 1\nspeed 100 60 20 ffffffff\nscript x",
        "version 1\nspeed 100 60 20 ffffffff\narc 100 60 50 0 361 2 ffffffff"}){
        check(!parse_custom_theme(bad,t),"invalid theme rejected");
        check(t.count==9&&t.max_mph==100,"last good theme preserved");
    }
    std::string many="version 1\n";
    for(int i=0;i<32;++i)many+="speed 100 60 20 ffffffff\n";
    check(parse_custom_theme(many,t)&&t.count==32,"exact layer budget");
    check(make_custom_layout({true,1,Unit::mph,Theme::minimal},t).count==32,"exact command budget");
    check(!parse_custom_theme(many+"speed 100 60 20 ffffffff\n",t),"over budget rejected");
    check(!parse_custom_theme(std::string(8193,'x'),t),"input byte budget");
    t.count=33;
    check(make_custom_layout({true,1,Unit::mph,Theme::minimal},t).count==0,"invalid in-memory theme");
    return failures?1:0;
}
