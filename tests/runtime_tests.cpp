#include "lards_speedo/runtime.hpp"
#include "lards_speedo/callback_recovery.hpp"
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
    auto toggle=runtime.key(ControlKey::f4);
    check(toggle.changed&&!toggle.save_attempted&&runtime.frame(now,1920,1080).ui.moving,"first press enters movement mode");
    auto key=runtime.key(ControlKey::left);
    check(key.changed&&!key.save_attempted&&!fs::exists(root/"speedo.conf"),"movement without disk write");
    check(runtime.frame(now,1920,1080).ui.x_percent==94,"position published");
    key=runtime.key(ControlKey::f4);
    check(key.save_attempted&&key.saved&&!runtime.frame(now,1920,1080).ui.moving,"second press persists and exits");
    check(!runtime.key(ControlKey::left).changed,"movement locked after save");
    fs::create_directory(root/"themes");
    {std::ofstream f(root/"themes"/"Community.speedo");f<<"version 1\nspeed 100 50 40 ffffffff\ntext 100 80 12 ffffffff COMMUNITY\n";}
    key=runtime.key(ControlKey::f11);
    check(key.refresh==CatalogStatus::ok,"opening discovers new theme");
    auto frame=runtime.frame(now,1920,1080);
    check(frame.ui_current&&frame.ui.selector_open&&frame.ui.count==5,"selector published");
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
    check(restarted.frame(now,1920,1080).ui_current,"fresh runtime UI");
    check(restarted.frame(now,1920,1080).ui.x_percent==94&&std::string_view(restarted.frame(now,1920,1080).layout.commands[1].label.data())=="COMMUNITY","restored theme and position");
    fs::remove(root/"themes"/"Community.speedo");
    Runtime missing(root);
    check(missing.initialize().selection==SelectionResult::builtin_fallback,"missing theme on restart");
    missing.tick(now,sample);
    check(std::string_view(missing.frame(now,1920,1080).layout.commands[1].label.data())=="MPH","built-in fallback");
    fs::remove(root/"speedo.conf");
    fs::create_directory(root/"speedo.conf");
    missing.key(ControlKey::f4);missing.key(ControlKey::right);
    key=missing.key(ControlKey::focus_lost);
    check(key.save_attempted&&!key.saved,"failed save reported");
    const auto recovered=missing.frame(now,1920,1080);
    check(recovered.ui_current&&!recovered.ui.moving&&!recovered.ui.selector_open,"focus loss publishes closed current UI even after failed save");
    fs::remove(root/"speedo.conf");
    check(missing.flush(),"retry succeeds");
    Preferences saved;
    check(load_runtime_preferences(root,saved)==ConfigResult::ok&&saved.x_percent==95,"retry persisted position");
    // Adapter retry path: no repeated disk I/O per tick, and no save while
    // editing an uncommitted position. Retry automatically after recovery.
    fs::remove(root/"speedo.conf");
    fs::create_directory(root/"speedo.conf");
    missing.key(ControlKey::f4);missing.key(ControlKey::left);
    key=missing.key(ControlKey::f4);
    check(key.save_attempted&&!key.saved,"explicit save initially fails");
    using namespace std::chrono_literals;
    check(!missing.retry_save(now),"retry initially deferred");
    check(!missing.retry_save(now+1999ms),"retry rate limited");
    auto retry=missing.retry_save(now+2s);
    check(retry.has_value()&&!*retry,"retry reports failure");
    fs::remove(root/"speedo.conf");
    missing.key(ControlKey::f4);missing.key(ControlKey::left);
    check(!missing.retry_save(now+4s)&&!fs::exists(root/"speedo.conf"),"no retry during unfinished edit");
    check(!missing.flush()&&!fs::exists(root/"speedo.conf"),"explicit flush cannot persist unfinished edit");
    missing.key(ControlKey::f4);
    check(load_runtime_preferences(root,saved)==ConfigResult::ok&&saved.x_percent==93,"new explicit save persists latest edit");
    check(!missing.retry_save(now+6s),"successful save clears retry");
    // Exhaustion is bounded even when the destination remains invalid.
    fs::remove(root/"speedo.conf");
    fs::create_directory(root/"speedo.conf");
    missing.key(ControlKey::f4);missing.key(ControlKey::right);missing.key(ControlKey::f4);
    check(!missing.retry_save(now+10s),"new save re-arms retry");
    for(int n=1;n<=3;++n){
        retry=missing.retry_save(now+10s+2s*n);
        check(retry.has_value()&&!*retry,"bounded retry fails while blocked");
    }
    fs::remove(root/"speedo.conf");
    check(!missing.retry_save(now+20s)&&!fs::exists(root/"speedo.conf"),"retry budget exhausted");
    // An explicit later save re-arms recovery; allow an automatic success.
    fs::create_directory(root/"speedo.conf");
    missing.key(ControlKey::f4);missing.key(ControlKey::right);missing.key(ControlKey::f4);
    check(!missing.retry_save(now+22s),"retry rearmed");
    fs::remove(root/"speedo.conf");
    retry=missing.retry_save(now+24s);
    check(retry.has_value()&&*retry,"automatic retry recovers");
    check(load_runtime_preferences(root,saved)==ConfigResult::ok&&saved.x_percent==95,"automatic retry persisted position");
    check(!missing.retry_save(now+26s),"no further retries after success");
    // A repeated reset still publishes the closed model for the renderer.
    missing.key(ControlKey::focus_lost);
    check(!missing.frame(now,1920,1080).ui.moving,"repeated reset remains closed");
    // A tick that drains multiple selector toggles reuses its first scan;
    // the next tick is allowed to discover newly installed files.
    Runtime batched(root);
    batched.initialize();
    check(batched.key(ControlKey::f11).refresh==CatalogStatus::ok,"first opening scans");
    {std::ofstream f(root/"themes"/"New.speedo");f<<"version 1\nspeed 100 50 40 ffffffff\n";}
    check(!batched.key(ControlKey::f11,false).refresh,"close does not scan");
    check(!batched.key(ControlKey::f11,false).refresh&&batched.frame(now,1920,1080).ui.total==4,
        "reopen within batch uses prior snapshot");
    batched.key(ControlKey::f11,false);
    check(batched.key(ControlKey::f11).refresh==CatalogStatus::ok&&batched.frame(now,1920,1080).ui.total==5,
        "next batch discovers new theme");
    CallbackRecovery recovery;
    check(recovery.can_attempt(now),"first callback allowed");
    for(int n=0;n<3;++n){
        const auto t=now+std::chrono::seconds(n);
        check(recovery.failed(t),"bounded recovery allowed");
        check(!recovery.can_attempt(t+249ms),"recovery backoff");
        check(recovery.can_attempt(t+250ms),"recovery due");
    }
    check(!recovery.failed(now+3s),"fourth failure disables recovery");
    check(!recovery.can_attempt(now+1h),"exhausted recovery remains disabled");
    return failures?1:0;
}
