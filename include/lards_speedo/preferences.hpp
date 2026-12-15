#pragma once
#include "render.hpp"
#include "theme_filename.hpp"
#include <utility>
#include <algorithm>
#include <cmath>
#include <charconv>
#include <string>
#include <string_view>
#include <system_error>

namespace lards_speedo {
struct Preferences {
    Settings display{};
    unsigned x_percent=95, y_percent=85;
    unsigned scale_percent=100, opacity_percent=100;
    std::string custom_filename; // empty selects the built-in fallback
};
inline bool valid_preferences(const Preferences& p) noexcept {
    return (p.display.unit==Unit::mph || p.display.unit==Unit::kmh) &&
        (p.display.theme==Theme::minimal || p.display.theme==Theme::digital_sport ||
         p.display.theme==Theme::classic_analog || p.display.theme==Theme::vice_neon) &&
        p.x_percent<=100 && p.y_percent<=100 &&
        p.scale_percent>=25 && p.scale_percent<=200 && p.opacity_percent<=100 &&
        (p.custom_filename.empty() || valid_theme_filename(p.custom_filename));
}
// Percentages anchor the 200x120 logical canvas within the available space.
inline Viewport viewport_for(const Preferences& p,float width,float height) noexcept {
    if(!valid_preferences(p)||!std::isfinite(width)||!std::isfinite(height)||width<=0||height<=0)
        return {0,0,1,0};
    const float scale=std::min({p.scale_percent/100.0f,width/200.0f,height/120.0f});
    return {std::max(0.0f,width-200*scale)*(p.x_percent/100.0f),
            std::max(0.0f,height-120*scale)*(p.y_percent/100.0f),
            scale,p.opacity_percent/100.0f};
}
inline constexpr std::string_view theme_key(Theme t) noexcept {
    switch(t) {
        case Theme::digital_sport:return "digital_sport";
        case Theme::classic_analog:return "classic_analog";
        case Theme::vice_neon:return "vice_neon";
        default:return "minimal";
    }
}
inline std::string_view trim(std::string_view s) noexcept {
    constexpr std::string_view ws=" \t\r";
    const auto start=s.find_first_not_of(ws);
    if(start==std::string_view::npos)return {};
    return s.substr(start,s.find_last_not_of(ws)-start+1);
}
inline bool parse_unsigned(std::string_view s,unsigned& value) noexcept {
    if(s.empty())return false;
    const auto r=std::from_chars(s.data(),s.data()+s.size(),value);
    return r.ec==std::errc{} && r.ptr==s.data()+s.size();
}
// Strict, bounded versioned key/value format; no partial updates on failure.
// Missing optional keys take defaults. Unknown/duplicate keys are rejected.
inline bool parse_preferences(std::string_view input,Preferences& output) {
    if(input.size()>4096)return false;
    if(input.substr(0,3)=="\xEF\xBB\xBF")input.remove_prefix(3);
    Preferences candidate;
    unsigned seen=0;
    while(!input.empty()) {
        const auto end=input.find('\n');
        const auto line=trim(input.substr(0,end));
        input=end==std::string_view::npos?std::string_view{}:input.substr(end+1);
        if(line.empty()||line.front()=='#')continue;
        const auto sep=line.find('=');
        if(sep==std::string_view::npos)return false;
        const auto key=trim(line.substr(0,sep)), value=trim(line.substr(sep+1));
        unsigned bit=0;
        if(key=="version"){bit=1;if(value!="1")return false;}
        else if(key=="enabled"){bit=2;if(value=="true")candidate.display.enabled=true;else if(value=="false")candidate.display.enabled=false;else return false;}
        else if(key=="unit"){bit=4;if(value=="mph")candidate.display.unit=Unit::mph;else if(value=="kmh")candidate.display.unit=Unit::kmh;else return false;}
        else if(key=="theme"){
            bit=8;
            if(value=="minimal")candidate.display.theme=Theme::minimal;
            else if(value=="digital_sport")candidate.display.theme=Theme::digital_sport;
            else if(value=="classic_analog")candidate.display.theme=Theme::classic_analog;
            else if(value=="vice_neon")candidate.display.theme=Theme::vice_neon;
            else return false;
        }
        else if(key=="x_percent"){bit=16;if(!parse_unsigned(value,candidate.x_percent))return false;}
        else if(key=="y_percent"){bit=32;if(!parse_unsigned(value,candidate.y_percent))return false;}
        else if(key=="scale_percent"){bit=64;if(!parse_unsigned(value,candidate.scale_percent))return false;}
        else if(key=="opacity_percent"){bit=128;if(!parse_unsigned(value,candidate.opacity_percent))return false;}
        else if(key=="custom_theme"){
            bit=256;
            if(!value.empty()&&!valid_theme_filename(value))return false;
            candidate.custom_filename.assign(value);
        }
        else return false;
        if(seen&bit)return false;
        seen|=bit;
    }
    if(!(seen&1)||!valid_preferences(candidate))return false;
    output=std::move(candidate);
    return true;
}
// Call outside the render callback. Empty result indicates invalid settings.
inline std::string serialize_preferences(const Preferences& p) {
    if(!valid_preferences(p))return {};
    std::string out="version=1\nenabled=";
    out+=p.display.enabled?"true":"false";
    out+="\nunit=";
    out+=p.display.unit==Unit::mph?"mph":"kmh";
    out+="\ntheme=";
    out+=theme_key(p.display.theme);
    out+="\nx_percent="+std::to_string(p.x_percent);
    out+="\ny_percent="+std::to_string(p.y_percent);
    out+="\nscale_percent="+std::to_string(p.scale_percent);
    out+="\nopacity_percent="+std::to_string(p.opacity_percent)+"\n";
    if(!p.custom_filename.empty())out+="custom_theme="+p.custom_filename+"\n";
    return out;
}
} // namespace lards_speedo
