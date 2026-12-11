#pragma once
#include "custom_theme.hpp"
#include <optional>
#include <chrono>

namespace lards_speedo {
// Host-neutral, single-threaded display state. A future adapter must synchronize
// game-thread telemetry and render-thread access; do not share this unsynchronized.
class Session {
public:
    using Clock = std::chrono::steady_clock;
    using Time = Clock::time_point;
    static constexpr auto sample_period = std::chrono::milliseconds(50);
    static constexpr auto stale_after = std::chrono::milliseconds(250);

    bool should_sample(Time now) const noexcept {
        return !sampled_ || now < last_ || now - last_ >= sample_period;
    }
    void accept(Telemetry sample, Time now) noexcept {
        telemetry_ = sample;
        last_ = now;
        sampled_ = true;
    }
    void invalidate() noexcept {
        sampled_ = false;
        telemetry_ = {};
    }
    // Called only on the owning thread. Reject invalid designs without replacing
    // the current selection. A new selection invalidates cached geometry.
    bool set_custom_theme(const CustomTheme& theme) noexcept {
        if (!valid_custom_theme(theme)) return false;
        custom_ = theme;
        cached_ = false;
        return true;
    }
    void clear_custom_theme() noexcept {
        if (custom_) { custom_.reset(); cached_ = false; }
    }
    const Layout& frame(Time now, const Settings& settings) noexcept {
        const auto next = sampled_ && now >= last_ && now-last_ < stale_after
            ? make_display(telemetry_, settings) : make_display({}, settings);
        if (!cached_ || next.visible != display_.visible ||
            next.speed != display_.speed || next.unit != display_.unit ||
            next.theme != display_.theme) {
            display_ = next;
            layout_ = custom_ ? make_custom_layout(next, *custom_) : make_layout(next);
            cached_ = true;
        }
        return layout_;
    }
private:
    Telemetry telemetry_{};
    Time last_{};
    bool sampled_ = false;
    bool cached_ = false;
    Display display_{};
    Layout layout_{};
    std::optional<CustomTheme> custom_;
};
} // namespace lards_speedo
