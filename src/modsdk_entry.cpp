#include "lards_speedo/runtime.hpp"
#include "lards_speedo/modsdk_speed.hpp"
#include "lards_speedo/modsdk_compat.hpp"
#include "lards_speedo/imgui_sink.hpp"
#include "lards_speedo/input_queue.hpp"
#include "lards_speedo/callback_recovery.hpp"
#include <atomic>
#include <memory>
#include <optional>
#include <cstring>

namespace {
using namespace lards_speedo;
using Clock=std::chrono::steady_clock;
std::int64_t milliseconds() noexcept {
    return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count();
}
struct State {
    State(const modsdk_api* a,modsdk_mod* s,const char* root):api(a),self(s),runtime(std::filesystem::u8path(root)){}
    const modsdk_api* api;
    modsdk_mod* self;
    Runtime runtime;
    ModSdkSpeed speed;
    InputQueue input;
    CallbackRecovery tick_recovery; // script thread only
    CallbackRecovery frame_recovery; // presentation thread only
    std::atomic<bool> ready{false};
    std::atomic<std::int64_t> heartbeat{-1};
    bool captured=false; // presentation thread only
    bool reset_sent=false;
    bool await_closed_ui=false; // presentation thread only
    std::uint64_t observed_reset=0; // presentation thread only
    std::atomic<bool> input_allowed{false};
    void capture(bool want) noexcept {
        if(want!=captured){api->overlay_capture_input(self,want?1:0);captured=want;}
    }
    void enqueue(ControlKey key) noexcept {input.push(key);}
    void log(modsdk_log_level level,const char* message) noexcept {
        if(api->log)api->log(self,level,message);
    }
};
std::unique_ptr<State> state;
void on_key(void* user,std::uint32_t vk,std::uint32_t modifiers){
    auto& s=*static_cast<State*>(user);
    if(!s.ready.load(std::memory_order_acquire)||!s.input_allowed.load(std::memory_order_acquire)||modifiers)return;
    if(vk==0x73)s.enqueue(ControlKey::f4);
    if(vk==0x7a)s.enqueue(ControlKey::f11);
}
void on_tick(void* user){
    auto& s=*static_cast<State*>(user);
    if(!s.ready.load(std::memory_order_acquire)||!s.tick_recovery.can_attempt(Clock::now()))return;
    try{
        // A queued burst of F11 toggles must not multiply directory I/O.
        // Preserve key order while reusing the first scan for this tick.
        bool catalog_scanned=false;
        s.input.drain([&](ControlKey k){
            const auto r=s.runtime.key(k,!catalog_scanned);
            if(r.refresh)catalog_scanned=true;
            if(r.save_attempted&&!r.saved)s.log(MODSDK_LOG_WARN,"Speedometer configuration could not be saved");
            if(r.refresh&&*r.refresh!=CatalogStatus::ok&&*r.refresh!=CatalogStatus::missing)
                s.log(MODSDK_LOG_WARN,"Speedometer theme refresh reported a problem; inspect the themes directory");
            if(r.refresh&&r.rejected_themes)
                s.log(MODSDK_LOG_WARN,"Speedometer skipped invalid or unreadable custom themes");
        });
        const auto now=Clock::now();
        if(const auto retry=s.runtime.retry_save(now);retry){
            if(*retry)s.log(MODSDK_LOG_INFO,"Speedometer configuration retry succeeded");
            else s.log(MODSDK_LOG_WARN,"Speedometer configuration retry failed");
        }
        s.runtime.tick(now,[&]{return s.speed.read();});
        s.heartbeat.store(milliseconds(),std::memory_order_release);
    }catch(...){
        s.heartbeat.store(-1,std::memory_order_release);
        s.input_allowed.store(false,std::memory_order_release);
        s.enqueue(ControlKey::focus_lost);
        if(s.tick_recovery.failed(Clock::now())){
            s.log(MODSDK_LOG_WARN,"Speedometer tick failed; attempting bounded recovery");
        }else{
            s.ready.store(false,std::memory_order_release);
            s.log(MODSDK_LOG_ERROR,"Speedometer tick recovery exhausted; disabled until restart");
        }
    }
}
void on_draw(void* user){
    auto& s=*static_cast<State*>(user);
    try{
        // A host may invoke callbacks during registration. Do not touch
        // runtime or queue state before activation, or after permanent disable.
        if(!s.ready.load(std::memory_order_acquire)){
            s.input_allowed.store(false,std::memory_order_release);
            s.capture(false);
            return;
        }
        if(!s.frame_recovery.can_attempt(Clock::now()))return;
        const auto beat=s.heartbeat.load(std::memory_order_acquire);
        const auto now=milliseconds();
        if(!s.ready.load(std::memory_order_acquire)||beat<0||now-beat>500||!ImGui::GetCurrentContext()){
            s.input_allowed.store(false,std::memory_order_release);
            s.await_closed_ui=true;
            s.capture(false);
            if(!s.reset_sent){s.enqueue(ControlKey::focus_lost);s.reset_sent=true;}
            return;
        }
        const auto& io=ImGui::GetIO();
        // A minimized or invalid display can make modal controls invisible.
        // Release host input and close modal state just as on focus loss.
        if(io.AppFocusLost||!usable_modal_viewport(io.DisplaySize.x,io.DisplaySize.y)){
            s.input_allowed.store(false,std::memory_order_release);
            s.await_closed_ui=true;
            s.capture(false);
            if(!s.reset_sent){s.enqueue(ControlKey::focus_lost);s.reset_sent=true;}
            return;
        }
        s.reset_sent=false;
        const auto before=s.input.reset_epoch();
        const bool was_recovering=s.input.recovering();
        // Snapshot preparation does not mutate ImGui. It can safely retry
        // after an input reset; exceptions during actual drawing cannot.
        std::optional<RuntimeFrame> prepared;
        try{
            prepared.emplace(s.runtime.frame(Clock::now(),io.DisplaySize.x,io.DisplaySize.y));
        }catch(...){
            s.input_allowed.store(false,std::memory_order_release);
            s.capture(false);
            s.await_closed_ui=true;
            s.enqueue(ControlKey::focus_lost);
            if(s.frame_recovery.failed(Clock::now()))
                s.log(MODSDK_LOG_WARN,"Speedometer frame preparation failed; attempting bounded recovery");
            else{
                s.ready.store(false,std::memory_order_release);
                s.log(MODSDK_LOG_ERROR,"Speedometer frame recovery exhausted; disabled until restart");
            }
            return;
        }
        const auto& frame=*prepared;
        const auto after=s.input.reset_epoch();
        if(before!=after||after!=s.observed_reset||was_recovering)s.await_closed_ui=true;
        s.observed_reset=after;
        const bool modal=frame.ui.moving||frame.ui.selector_open;
        if(s.input.recovering())s.await_closed_ui=true;
        if(s.await_closed_ui){
            s.input_allowed.store(false,std::memory_order_release);
            s.capture(false);
            // Do not trust an old mailbox snapshot after focus loss. A
            // completed reset AND a closed UI must be observed first.
            if(frame.ui_current&&before==after&&!was_recovering&&!s.input.recovering()&&s.input.reset_epoch()==after&&!modal){
                s.await_closed_ui=false;
                s.input_allowed.store(true,std::memory_order_release);
            }
            draw_imgui(frame.layout,frame.viewport);
            return;
        }
        // The selector is not drawn on contention. Do not retain keyboard
        // capture for an invisible menu or accept keys on a stale snapshot.
        if(!frame.ui_current){
            s.input_allowed.store(false,std::memory_order_release);
            s.capture(false);
            draw_imgui(frame.layout,frame.viewport);
            return;
        }
        // Draw first so a missing foreground list or font cannot leave an
        // invisible selector holding the game's input.
        draw_imgui(frame.layout,frame.viewport);
        if(frame.ui.selector_open&&!draw_selector_imgui(frame.ui,io.DisplaySize.x,io.DisplaySize.y)){
            s.input_allowed.store(false,std::memory_order_release);
            s.capture(false);
            s.await_closed_ui=true;
            s.enqueue(ControlKey::focus_lost);
            return;
        }
        if(!s.ready.load(std::memory_order_acquire)||s.input.recovering()||s.input.reset_epoch()!=after){
            s.input_allowed.store(false,std::memory_order_release);
            s.capture(false);
            s.await_closed_ui=true;
            return;
        }
        s.input_allowed.store(true,std::memory_order_release);
        s.capture(modal);
        // Use the host's captured ImGui input only while this mod's UI is open.
        // Do not claim arrow keys globally or poll the OS.
        if(modal){
            const auto key=[&](ImGuiKey imgui,ControlKey control,bool repeat=false){
                if(ImGui::IsKeyPressed(imgui,repeat))s.enqueue(control);
            };
            key(ImGuiKey_UpArrow,ControlKey::up,true);key(ImGuiKey_DownArrow,ControlKey::down,true);
            key(ImGuiKey_LeftArrow,ControlKey::left,true);key(ImGuiKey_RightArrow,ControlKey::right,true);
            key(ImGuiKey_Escape,ControlKey::escape); // emergency exit from either modal
            if(frame.ui.selector_open)key(ImGuiKey_Enter,ControlKey::enter);
        }
    }catch(...){
        s.input_allowed.store(false,std::memory_order_release);
        s.capture(false);
        s.ready.store(false,std::memory_order_release);
        s.log(MODSDK_LOG_ERROR,"Speedometer overlay failed; disabled until restart");
    }
}
}
MODSDK_DEFINE_API_EXPORT()
MODSDK_EXPORT int modsdk_mod_load(const modsdk_api* api,modsdk_mod* self){
    // Validate the advertised extent before reading version or callback
    // fields. Offsets come from the pinned SDK header, not hardcoded values.
    constexpr auto version_end=std::max({
        offsetof(modsdk_api,major)+sizeof(api->major),
        offsetof(modsdk_api,minor)+sizeof(api->minor)});
    constexpr auto callbacks_end=std::max({
        offsetof(modsdk_api,game)+sizeof(api->game),
        offsetof(modsdk_api,mod_dir)+sizeof(api->mod_dir),
        offsetof(modsdk_api,key_claim)+sizeof(api->key_claim),
        offsetof(modsdk_api,overlay_add)+sizeof(api->overlay_add),
        offsetof(modsdk_api,overlay_capture_input)+sizeof(api->overlay_capture_input),
        offsetof(modsdk_api,tick_add)+sizeof(api->tick_add),
        offsetof(modsdk_api,log)+sizeof(api->log)});
    if(!api||!self||api->size<version_end||api->major!=1||api->minor<6||
        api->size<callbacks_end)return 1;
    // Only use the logger after validating the compatible API version and extent.
    const auto reject=[&](const char* reason){
        if(api->log)api->log(self,MODSDK_LOG_ERROR,reason);
        return 1;
    };
    if(!api->game||!api->mod_dir||!api->key_claim||!api->overlay_add||
        !api->overlay_capture_input||!api->tick_add)
        return reject("Speedometer load refused: required host callback missing");
    try{
        if(const auto* reason=modsdk_game_rejection(classify_modsdk_game(api->game())))
            return reject(reason);
        const auto* root=api->mod_dir(self);
        if(!root||!*root)return reject("Speedometer load refused: mod directory unavailable");
        // Do not replace callback-owned state on an unexpected second load.
        if(state)return reject("Speedometer load refused: adapter state already exists");
        // Until registration is attempted, no callback can own the candidate.
        // A pre-registration failure destroys it and permits another load.
        auto candidate=std::make_unique<State>(api,self,root);
        auto& s=*candidate;
        if(!s.speed.initialize(api,self)){s.log(MODSDK_LOG_ERROR,"Native signatures unavailable");return 1;}
        const auto start=s.runtime.initialize();
        if(start.selection==SelectionResult::invalid)
            return reject("Speedometer load refused: initial theme selection invalid");
        if(start.config==ConfigResult::invalid)
            s.log(MODSDK_LOG_WARN,"Invalid configuration; using defaults");
        else if(start.config==ConfigResult::io_error)
            s.log(MODSDK_LOG_WARN,"Configuration unreadable or unsafe; using defaults");
        if(start.catalog!=CatalogStatus::ok&&start.catalog!=CatalogStatus::missing)
            s.log(MODSDK_LOG_WARN,"Speedometer startup theme catalog reported a problem");
        if(start.rejected_themes)
            s.log(MODSDK_LOG_WARN,"Speedometer skipped invalid or unreadable custom themes");
        if(start.selection==SelectionResult::builtin_fallback)
            s.log(MODSDK_LOG_WARN,"Speedometer custom theme unavailable; using built-in fallback");
        // Once any registration is attempted, keep the callback context alive
        // and inactive on failure. The pinned ABI has no proven failed-load
        // rollback contract; do not free a context the host might still hold.
        state=std::move(candidate);
        if(api->key_claim(self,0x73,0,on_key,&s)!=MODSDK_OK)
            return reject("Speedometer registration refused: F4 key");
        if(api->key_claim(self,0x7a,0,on_key,&s)!=MODSDK_OK)
            return reject("Speedometer registration refused: F11 key");
        if(api->tick_add(self,on_tick,&s)!=MODSDK_OK)
            return reject("Speedometer registration refused: tick");
        if(api->overlay_add(self,on_draw,&s)!=MODSDK_OK)
            return reject("Speedometer registration refused: overlay");
        s.ready.store(true,std::memory_order_release);
        s.log(MODSDK_LOG_INFO,"Lard's Speedo experimental adapter initialized");
        return 0;
    }catch(...){return reject("Speedometer load failed: initialization exception");}
}
// No hot-unload export in the first experimental build: disabling requires a
// restart. The host must not free callback state while calls are in flight.
