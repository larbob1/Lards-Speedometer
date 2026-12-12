#include "lards_speedo/theme_io.hpp"
#include <iostream>
#include <sstream>
using namespace lards_speedo;
int main(){
    int failures=0;
    auto check=[&](bool ok,const char* msg){if(!ok){++failures;std::cerr<<msg<<'\n';}};
    const std::string source="version 1\nmax_mph 150\nspeed 100 60 32 00abcdef\nunit 100 90 12 ffffffff\n"
        "text 100 10 10 ffff00ff TEST LABEL\nrect 10 100 180 10 00000000\nbar 10 100 180 10 ffff00ff\n"
        "line 10 10 20 20 2 ffffffff\narc 100 60 40 -90 180 2 ffffffff\n"
        "sweep 100 60 40 -90 180 2 ffffffff\nneedle 100 60 35 -90 180 2 ff0000ff\n";
    CustomTheme theme;
    std::istringstream in(source);
    check(import_theme(in,theme),"import all nine kinds");
    const auto exported=export_custom_theme(theme);
    check(exported==source,"canonical all-kind round trip");
    std::ostringstream out;
    check(write_theme(out,theme)&&out.str()==source,"write complete theme");
    CustomTheme copy;
    check(parse_custom_theme(exported,copy)&&export_custom_theme(copy)==exported,"reimport stable");
    auto layout=make_custom_layout({true,75,Unit::mph,Theme::minimal},copy);
    check(layout.count==9&&layout.commands[4].a==90,"dynamic bindings survive export");
    std::istringstream too_big(std::string(8193,'x'));
    check(!import_theme(too_big,theme)&&export_custom_theme(theme)==source,"oversized stream rejected");
    std::istringstream malformed("version 2");
    check(!import_theme(malformed,theme)&&export_custom_theme(theme)==source,"bad input preserves theme");
    std::istringstream exact(source+std::string(8192-source.size(),' '));
    check(import_theme(exact,theme),"exact size accepted");
    std::ostringstream broken;
    broken.setstate(std::ios::badbit);
    check(!write_theme(broken,theme),"write failure reported");
    CustomTheme invalid;
    check(export_custom_theme(invalid).empty()&&!write_theme(out,invalid),"invalid export rejected");
    theme.layers[2].text[0]=' ';
    check(export_custom_theme(theme).empty(),"ambiguous whitespace rejected");
    return failures?1:0;
}
