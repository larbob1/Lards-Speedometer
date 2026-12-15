#include "lards_speedo/controls.hpp"
#include <iostream>
using namespace lards_speedo;
namespace fs=std::filesystem;
int main(){
    int failures=0;
    auto check=[&](bool ok,const char* msg){if(!ok){++failures;std::cerr<<msg<<'\n';}};
    const auto root=fs::temp_directory_path()/("speedo-controls-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code ec;
    if(!fs::create_directory(root,ec)||ec)return 1;
    struct Cleanup{fs::path path;~Cleanup(){std::error_code e;fs::remove_all(path,e);}} cleanup{root};
    {std::ofstream f(root/"NeonSport.speedo");f<<"version 1\nspeed 100 50 40 ffffffff\ntext 100 80 12 ffffffff NEON\n";}
    ThemeCatalog catalog;check(catalog.refresh(root)==CatalogStatus::ok,"catalog");
    Preferences p;Bridge bridge;Controls c;
    auto key=[&](ControlKey k){return c.handle(k,p,bridge,catalog);};
    check(!key(ControlKey::left).changed&&p.x_percent==95,"unmodified arrows ignored");
    key(ControlKey::f4);
    check(c.moving()&&key(ControlKey::left).changed&&p.x_percent==94,"F4 enables movement left");
    check(key(ControlKey::up).changed&&p.y_percent==84,"F4 enables movement up");
    for(int i=0;i<120;++i)key(ControlKey::left);
    check(p.x_percent==0&&!key(ControlKey::left).changed,"clamp position");
    check(key(ControlKey::f4).save&&!c.moving(),"second F4 saves and exits");
    check(!key(ControlKey::left).changed,"arrows disabled after save");
    check(!key(ControlKey::f4).save&&c.moving(),"third F4 starts a new move");
    check(!key(ControlKey::f4).save&&!c.moving(),"unchanged position needs no save");
    check(key(ControlKey::f11).changed,"opening selector reports change");
    check(c.selector_open()&&c.choices().size()==5&&c.highlighted()==2,"opens on current theme");
    check(c.choices()[4].label=="NeonSport.speedo","exact custom filename");
    check(key(ControlKey::down).changed&&key(ControlKey::down).changed,"navigation reports change");
    check(c.highlighted()==4&&p.custom_filename.empty(),"arrows highlight without changing");
    check(key(ControlKey::enter).save&&!c.selector_open()&&p.custom_filename=="NeonSport.speedo","confirm community");
    const Bridge::Time now{};bridge.tick(now,[]{return Telemetry{20,true,true};});
    check(std::string_view(bridge.frame(now).commands[1].label.data())=="NEON","community activated");
    key(ControlKey::f11);
    check(c.highlighted()==4,"reopen current custom");
    key(ControlKey::down);check(c.highlighted()==0,"wrap selection");
    check(key(ControlKey::escape).changed,"Escape reports selector close");check(!c.selector_open()&&p.custom_filename=="NeonSport.speedo","cancel");
    key(ControlKey::f11);key(ControlKey::down);
    check(key(ControlKey::enter).save&&p.custom_filename.empty()&&p.display.theme==Theme::digital_sport,"switch builtin");
    key(ControlKey::f11);key(ControlKey::f4);
    check(!c.moving(),"selector takes precedence");
    check(key(ControlKey::f11).changed&&!c.selector_open(),"F11 reports selector close");
    key(ControlKey::f4);key(ControlKey::right);
    check(key(ControlKey::f11).save&&c.selector_open()&&!c.moving(),"opening selector finishes movement");
    key(ControlKey::f11);key(ControlKey::f4);key(ControlKey::right);
    check(key(ControlKey::focus_lost).save&&!c.moving(),"focus loss clears movement and saves");
    check(!key(ControlKey::right).changed,"no stuck keys");
    key(ControlKey::f4);key(ControlKey::right);
    check(key(ControlKey::escape).save&&!c.moving(),"Escape safely exits movement");
    check(!key(ControlKey::right).changed,"arrows inactive after emergency exit");
    key(ControlKey::f11);key(ControlKey::up);
    fs::remove(root/"NeonSport.speedo");catalog.refresh(root);
    check(!key(ControlKey::enter).save&&c.selector_open()&&p.custom_filename.empty(),"removed theme rejected");
    check(key(ControlKey::focus_lost).changed&&!c.selector_open(),"focus loss reports selector close");
    check(!key(ControlKey::focus_lost).changed,"already closed reset is unchanged");
    return failures?1:0;
}
