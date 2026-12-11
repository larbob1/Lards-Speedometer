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
        last_tick_ = now;
        started_ = true;
        // Read must return an invalid sample on a host query failure.
        const Telemetry sample = read();
        std::lock_guard<std::mutex> lock(mutex_);
        sample_ = sample;
        time_ = now;
        published_ = true;
    }
    void set_settings(Settings settings) {
        std::lock_guard<std::mutex> lock(mutex_);
        settings_ = settings;
    }
    // Only the render thread uses the returned reference, until its next frame.
    const Layout& frame(Time now) {
        std::unique_lock<std::mutex> lock(mutex_, std::try_to_lock);
        if (!lock.owns_lock()) return empty_;
        const auto sample = sample_;
        const auto time = time_;
        const auto settings = settings_;
        const bool published = published_;
        lock.unlock();
        if (published) session_.accept(sample,time);
        else session_.invalidate();
        return session_.frame(now,settings);
    }
private:
    bool started_ = false;
    Time last_tick_{};
    std::mutex mutex_;
    Telemetry sample_{};
    Time time_{};
    bool published_ = false;
    Settings settings_{};
    Session session_{};
    const Layout empty_{};
};
} // namespace lards_speedo
