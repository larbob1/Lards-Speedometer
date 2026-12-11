#include "lards_speedo/runtime.hpp"
#include <iostream>
using namespace lards_speedo;
namespace fs=std::filesystem;
int main(){
    int failures=0;
    auto check=[&](bool ok,const char* msg){if(!ok){++failures;std::cerr<<msg<<'\n';}};
    const auto root=fs::temp_directory_path()/("speedo-runtime-flow-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code ec;if(!fs::create_directory(root,ec)||ec)return 1;
    struct Cleanup{fs::path path;~Cleanup(){std::error_code e;fs::remove_all(path,e);}} cleanup{root};
    Runtime runtime(root);
    auto startup=runtime.initialize();
    check(startup.config==ConfigResult::missing&&startup.catalog==CatalogStatus::missing&&startup.selection==SelectionResult::applied,"clean install");
    const Bridge::Time now{};
    check(runtime.frame(now,1920,1080).layout.count==0,"no telemetry hidden");
    int reads=0;
    auto sample=[&]{++reads;return Telemetry{20,true,true};};
    runtime.tick(now,sample);
    runtime.tick(now+std::chrono::milliseconds(10),sample);
    check(reads==1&&runtime.frame(now+std::chrono::milliseconds(10),1920,1080).layout.count==2,"sample throttling");
    runtime.key(ControlKey::f4_down);
    auto key=runtime.key(ControlKey::left);
    check(key.changed&&!key.save_attempted&&!fs::exists(root/"speedo.conf"),"movement without disk write");
    check(runtime.frame(now,1920,1080).ui.x_percent==94,"position published");
    key=runtime.key(ControlKey::f4_up);
    check(key.save_attempted&&key.saved,"release persisted");
    fs::create_directory(root/"themes");
    {std::ofstream f(root/"themes"/"Community.speedo");f<<"version 1\nspeed 100 50 40 ffffffff\ntext 100 80 12 ffffffff COMMUNITY\n";}
    key=runtime.key(ControlKey::f11);
    check(key.refresh==CatalogStatus::ok,"opening discovers new theme");
    auto frame=runtime.frame(now,1920,1080);
    check(frame.ui.selector_open&&frame.ui.count==5,"selector published");
    runtime.key(ControlKey::down);runtime.key(ControlKey::down);
    check(runtime.frame(now,1920,1080).ui.rows[4].highlighted,"highlight published");
    key=runtime.key(ControlKey::enter);
    check(key.saved&&!runtime.frame(now,1920,1080).ui.selector_open,"confirm persisted and closes");
    check(std::string_view(runtime.frame(now,1920,1080).layout.commands[1].label.data())=="COMMUNITY","live selection");
    check(runtime.frame(now+std::chrono::seconds(1),1920,1080).layout.count==0,"stale hidden");
    Runtime restarted(root);
    startup=restarted.initialize();
    restarted.tick(now,sample);
    check(startup.config==ConfigResult::ok&&startup.selection==SelectionResult::applied,"restart");
    check(restarted.frame(now,1920,1080).ui.x_percent==94&&std::string_view(restarted.frame(now,1920,1080).layout.commands[1].label.data())=="COMMUNITY","restored theme and position");
    fs::remove(root/"themes"/"Community.speedo");
    Runtime missing(root);
    check(missing.initialize().selection==SelectionResult::builtin_fallback,"missing theme on restart");
    missing.tick(now,sample);
    check(std::string_view(missing.frame(now,1920,1080).layout.commands[1].label.data())=="MPH","built-in fallback");
    fs::remove(root/"speedo.conf");
    fs::create_directory(root/"speedo.conf");
    missing.key(ControlKey::f4_down);missing.key(ControlKey::right);
    key=missing.key(ControlKey::focus_lost);
    check(key.save_attempted&&!key.saved,"failed save reported");
    fs::remove(root/"speedo.conf");
    check(missing.flush(),"retry succeeds");
    Preferences saved;
    check(load_runtime_preferences(root,saved)==ConfigResult::ok&&saved.x_percent==95,"retry persisted position");
    return failures?1:0;
}
