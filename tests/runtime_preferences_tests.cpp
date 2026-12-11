#include "lards_speedo/runtime_preferences.hpp"
#include <iostream>
#include <sstream>
using namespace lards_speedo;
namespace fs=std::filesystem;
int main(){
    int failures=0;
    auto check=[&](bool ok,const char* msg){if(!ok){++failures;std::cerr<<msg<<'\n';}};
    const auto root=fs::temp_directory_path()/("speedo-runtime-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code ec;
    if(!fs::create_directory(root,ec)||ec)return 1;
    struct Cleanup{fs::path path;~Cleanup(){std::error_code e;fs::remove_all(path,e);}} cleanup{root};
    Preferences p;
    check(load_runtime_preferences(root,p)==ConfigResult::missing,"clean install");
    check(parse_preferences("version=1\n",p)&&p.custom_filename.empty(),"legacy configuration");
    const auto original=serialize_preferences(p);
    for(auto s:{"version=1\ncustom_theme=../bad.speedo","version=1\ncustom_theme=CON.speedo","version=1\ncustom_theme=a.speedo\ncustom_theme=b.speedo"}){
        check(!parse_preferences(s,p)&&serialize_preferences(p)==original,"bad selection rejected transactionally");
    }
    ThemeCatalog catalog;
    fs::create_directory(root/"themes");
    {std::ofstream f(root/"themes"/"Community.speedo");f<<"version 1\nspeed 100 50 40 ffffffff\ntext 100 80 12 ffffffff COMMUNITY\n";}
    check(catalog.refresh(root/"themes")==CatalogStatus::ok,"discover installed file");
    Bridge bridge;const Bridge::Time now{};
    bridge.tick(now,[]{return Telemetry{20,true,true};});
    check(select_builtin(bridge,p,Theme::minimal),"select builtin");
    check(select_custom(bridge,p,catalog,"Community.speedo"),"select community without designer");
    check(std::string_view(bridge.frame(now).commands[1].label.data())=="COMMUNITY","community activated");
    check(!select_custom(bridge,p,catalog,"Missing.speedo")&&p.custom_filename=="Community.speedo","bad selection preserves active");
    p.opacity_percent=75;
    check(save_runtime_preferences(root,p),"first save");
    p.display.unit=Unit::kmh;
    check(save_runtime_preferences(root,p),"replace config");
    Preferences loaded;
    check(load_runtime_preferences(root,loaded)==ConfigResult::ok&&serialize_preferences(loaded)==serialize_preferences(p),"restart config round trip");
    Bridge restarted;
    restarted.tick(now,[]{return Telemetry{20,true,true};});
    check(restore_selection(restarted,loaded,catalog)==SelectionResult::applied,"restore after restart");
    const auto& frame=restarted.frame(now);
    check(frame.count==2&&std::string_view(frame.commands[0].label.data())=="72"&&std::string_view(frame.commands[1].label.data())=="COMMUNITY","restored custom and units");
    fs::remove(root/"themes"/"Community.speedo");
    check(catalog.refresh(root/"themes")==CatalogStatus::ok,"refresh missing selection");
    check(restore_selection(restarted,loaded,catalog)==SelectionResult::builtin_fallback,"missing theme fallback");
    check(std::string_view(restarted.frame(now).commands[1].label.data())=="km/h","builtin remains usable");
    check(loaded.custom_filename=="Community.speedo","saved choice retained");
    check(select_builtin(restarted,loaded,Theme::vice_neon)&&loaded.custom_filename.empty(),"explicit builtin clears custom choice");
    check(save_runtime_preferences(root,loaded),"save builtin");
    Preferences reread;
    check(load_runtime_preferences(root,reread)==ConfigResult::ok&&reread.custom_filename.empty()&&reread.display.theme==Theme::vice_neon,"builtin persisted");
    std::istringstream oversized(std::string(4097,'x'));
    check(!read_preferences(oversized,reread),"bounded configuration");
    auto bad=reread;bad.custom_filename="../x.speedo";
    check(!save_runtime_preferences(root,bad),"invalid config not written");
    check(load_runtime_preferences(root,reread)==ConfigResult::ok&&reread.display.theme==Theme::vice_neon,"previous file preserved");
    return failures?1:0;
}
