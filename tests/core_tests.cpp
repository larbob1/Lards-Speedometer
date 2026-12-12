#include "lards_speedo/core.hpp"
#include <array>
#include <iostream>
#include <limits>

using namespace lards_speedo;
int failures = 0;
void check(bool condition, const char* label) {
    if (!condition) { std::cerr << "FAIL: " << label << '\n'; ++failures; }
}
int main() {
    Settings s{};
    check(make_display({0, true, true}, s).visible, "stationary vehicle visible");
    check(make_display({0, true, true}, s).speed == 0, "stationary speed");
    check(make_display({26.8224, true, true}, s).speed == 60, "60 mph");
    check(make_display({1, true, true}, s).speed == 2, "mph rounding");
    s.unit = Unit::kmh;
    check(make_display({25, true, true}, s).speed == 90, "90 km/h");
    check(unit_label(s.unit) == "km/h", "metric label");
    check(unit_label(Unit::mph) == "MPH", "imperial label");
    check(!make_display({25, false, true}, s).visible, "hidden on foot");
    check(!make_display({25, true, false}, s).visible, "invalid telemetry");
    check(!make_display({-1, true, true}, s).visible, "negative magnitude");
    check(!make_display({1001, true, true}, s).visible, "implausible magnitude");
    check(!make_display({std::numeric_limits<double>::infinity(), true, true}, s).visible, "infinite speed");
    check(!make_display({std::numeric_limits<double>::quiet_NaN(), true, true}, s).visible, "NaN speed");
    s.enabled = false;
    check(!make_display({25, true, true}, s).visible, "disabled");
    s.enabled = true;
    constexpr std::array themes{Theme::digital_sport, Theme::classic_analog, Theme::minimal, Theme::vice_neon};
    constexpr std::array names{"Digital Sport", "Classic Analog", "Minimal", "Vice Neon"};
    for (std::size_t i = 0; i < themes.size(); ++i) {
        s.theme = themes[i];
        const auto d = make_display({25, true, true}, s);
        check(d.visible && d.speed == 90 && d.theme == themes[i], "theme independent speed");
        check(theme_name(themes[i]) == names[i], "theme name");
    }
    std::cout << (failures ? "Failures: " : "All checks passed; failures: ") << failures << '\n';
    return failures == 0 ? 0 : 1;
}
