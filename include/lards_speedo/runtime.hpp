#pragma once
#include "selector_overlay.hpp"

namespace lards_speedo {
struct StartupResult {
    ConfigResult config;
    CatalogStatus catalog;
    SelectionResult selection;
    std::size_t rejected_themes=0;
};
struct KeyResult {
    bool changed=false;
    bool save_attempted=false;
    bool saved=false;
    std::optional<CatalogStatus> refresh;
    std::size_t rejected_themes=0;
};
struct RuntimeFrame {
    const Layout& layout;
    Viewport viewport;
    const UiSnapshot& ui;
    bool ui_current;
};
// Owns the existing runtime components, without Qt or any host-specific API.
// Initialize once before registering callbacks. Stop/drain all callbacks
// before destruction. Key and save operations share one control thread;
// tick has one script-thread producer; frame has one rendering consumer.
class Runtime {
public:
    explicit Runtime(std::filesystem::path root):root_(std::move(root)){}
    StartupResult initialize(){
        const auto config=load_runtime_preferences(root_,preferences_);
        const auto catalog=catalog_.refresh(root_/"themes");
        const auto selection=restore_selection(bridge_,preferences_,catalog_);
        mailbox_.publish(make_ui_snapshot(controls_,preferences_,&catalog_));
        return {config,catalog,selection,catalog_.rejected_count()};
    }
    // The adapter may reuse the current catalog for additional opens in
    // the same input batch. A normal opening still refreshes from disk.
    KeyResult key(ControlKey key,bool allow_catalog_refresh=true){
        KeyResult result;
        const bool was_open=controls_.selector_open();
        const auto old_highlight=controls_.highlighted();
        if(key==ControlKey::f11&&!was_open&&allow_catalog_refresh){
            result.refresh=catalog_.refresh(root_/"themes");
            result.rejected_themes=catalog_.rejected_count();
        }
        const auto action=controls_.handle(key,preferences_,bridge_,catalog_);
        result.changed=action.changed||was_open!=controls_.selector_open()||
            old_highlight!=controls_.highlighted();
        // Record the save intent before publication: a failed mailbox lock
        // must not discard a completed position/theme change.
        if(action.save){
            pending_save_=true;
            retry_count_=0;
            retry_due_.reset();
        }
        // A recovery reset must publish a closed snapshot even when the
        // control model was already closed before a previous exception.
        if(result.changed||key==ControlKey::focus_lost)
            mailbox_.publish(make_ui_snapshot(controls_,preferences_,&catalog_));
        if(action.save){
            result.save_attempted=true;
            result.saved=flush();
        }
        return result;
    }
    // Retry a failed explicit save from the control thread, including at
    // orderly shutdown, after a focus_lost event finishes position editing.
    bool flush(){
        if(!pending_save_)return true;
        // A prior failed save must not persist a new, unfinished edit.
        if(controls_.moving())return false;
        if(!save_runtime_preferences(root_,preferences_))return false;
        pending_save_=false;return true;
    }
    // Only the control thread retries explicit failed saves. Bound the
    // number and frequency; never persist an unfinished position edit.
    std::optional<bool> retry_save(Bridge::Time now){
        if(!pending_save_||controls_.moving()||retry_count_>=3)return std::nullopt;
        if(!retry_due_){retry_due_=now+std::chrono::seconds(2);return std::nullopt;}
        if(now<*retry_due_)return std::nullopt;
        ++retry_count_;
        retry_due_=now+std::chrono::seconds(2);
        return flush();
    }
    template<class Read>
    void tick(Bridge::Time now,Read&& read){
        bridge_.tick(now,std::forward<Read>(read));
    }
    RuntimeFrame frame(Bridge::Time now,float width,float height){
        const bool current=mailbox_.read_current(render_ui_);
        return {bridge_.frame(now),render_ui_.viewport(width,height),render_ui_,current};
    }
private:
    std::filesystem::path root_;
    Preferences preferences_{};
    ThemeCatalog catalog_;
    Controls controls_;
    Bridge bridge_;
    UiMailbox mailbox_;
    UiSnapshot render_ui_{};
    bool pending_save_=false;
    unsigned retry_count_=0;
    std::optional<Bridge::Time> retry_due_;
};
} // namespace lards_speedo
