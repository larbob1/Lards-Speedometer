#pragma once
#include "session.hpp"
#include <mutex>

namespace lards_speedo {
// One script-thread producer, one render-thread consumer. No game calls under
// the mutex. The render thread never waits for a producer or settings callback.
class Bridge {
public:
    using Time = Session::Time;
    template<class Read>
    void tick(Time now, Read&& read) {
        if (started_ && now >= last_tick_ && now-last_tick_ < Session::sample_period) return;
        // A thrown query must invalidate the previous reading, rather than
        // refresh its lifetime or suppress the next recovery attempt.
        Telemetry sample{};
        try {
            sample = read();
        } catch (...) {
            started_ = false;
            std::lock_guard<std::mutex> lock(mutex_);
            published_ = false;
            throw;
        }
        std::lock_guard<std::mutex> lock(mutex_);
        sample_ = sample;
        time_ = now;
        published_ = true;
        last_tick_ = now;
        started_ = true;
    }
    void set_settings(Settings settings) {
        std::lock_guard<std::mutex> lock(mutex_);
        settings_ = settings;
    }
    // Publish a complete selection in one transaction. The caller supplies
    // validated preferences and a catalog-owned theme (or a built-in fallback).
    bool configure(Settings settings,const CustomTheme* theme) {
        if(theme&&!valid_custom_theme(*theme))return false;
        std::lock_guard<std::mutex> lock(mutex_);
        settings_=settings;
        if(theme)custom_=*theme;else custom_.reset();
        custom_dirty_=true;
        return true;
    }
    // Parsing/validation belongs to a control thread, never the render callback.
    bool set_custom_theme(const CustomTheme& theme) {
        if (!valid_custom_theme(theme)) return false;
        std::lock_guard<std::mutex> lock(mutex_);
        custom_ = theme;
        custom_dirty_ = true;
        return true;
    }
    void clear_custom_theme() {
        std::lock_guard<std::mutex> lock(mutex_);
        custom_.reset();
        custom_dirty_ = true;
    }
    // Only the render thread uses the returned reference, until its next frame.
    const Layout& frame(Time now) {
        std::unique_lock<std::mutex> lock(mutex_, std::try_to_lock);
        // Use only render-owned state on contention, and still expire stale telemetry.
        if (!lock.owns_lock()) return session_.frame(now,render_settings_);
        const auto sample = sample_;
        const auto time = time_;
        render_settings_ = settings_;
        const bool published = published_;
        // Copy the bounded design only when its selection changes.
        const bool changed = custom_dirty_;
        if (changed) {
            if (custom_) session_.set_custom_theme(*custom_);
            else session_.clear_custom_theme();
            custom_dirty_ = false;
        }
        lock.unlock();
        if (published) session_.accept(sample,time);
        else session_.invalidate();
        return session_.frame(now,render_settings_);
    }
private:
    friend struct BridgeTestAccess; // deterministic contention regression test
    bool started_ = false;
    Time last_tick_{};
    std::mutex mutex_;
    Telemetry sample_{};
    Time time_{};
    bool published_ = false;
    Settings settings_{};
    std::optional<CustomTheme> custom_;
    bool custom_dirty_ = false;
    Session session_{};
    Settings render_settings_{}; // render thread only
};
} // namespace lards_speedo
