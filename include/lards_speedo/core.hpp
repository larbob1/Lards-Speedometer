#pragma once
#include <cmath>
#include <cstdint>
#include <string_view>

namespace lards_speedo {
enum class Unit : std::uint8_t { mph, kmh };
enum class Theme : std::uint8_t { digital_sport, classic_analog, minimal, vice_neon };
struct Settings {
    Unit unit = Unit::mph;
    Theme theme = Theme::minimal;
    bool enabled = true;
};
struct Telemetry {
    double metres_per_second = 0.0; // magnitude, not signed velocity
    bool in_vehicle = false;
    bool valid = false;
};
struct Display {
    bool visible = false;
    unsigned speed = 0;
    Unit unit = Unit::mph;
    Theme theme = Theme::minimal;
};
constexpr std::string_view unit_label(Unit unit) noexcept {
    return unit == Unit::kmh ? "km/h" : "MPH";
}
constexpr std::string_view theme_name(Theme theme) noexcept {
    switch (theme) {
        case Theme::digital_sport: return "Digital Sport";
        case Theme::classic_analog: return "Classic Analog";
        case Theme::minimal: return "Minimal";
        case Theme::vice_neon: return "Vice Neon";
    }
    return "Minimal";
}
inline Display make_display(const Telemetry& sample, const Settings& settings) noexcept {
    Display result{false, 0, settings.unit, settings.theme};
    if (!settings.enabled || !sample.valid || !sample.in_vehicle ||
        !std::isfinite(sample.metres_per_second) || sample.metres_per_second < 0.0 ||
        sample.metres_per_second > 1000.0) {
        return result;
    }
    const double factor = settings.unit == Unit::kmh ? 3.6 : 3600.0 / 1609.344;
    result.speed = static_cast<unsigned>(std::round(sample.metres_per_second * factor));
    result.visible = true;
    return result;
}
} // namespace lards_speedo
