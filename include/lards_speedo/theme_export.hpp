#pragma once
#include "custom_theme.hpp"
#include <string>

namespace lards_speedo {
// Canonical, portable representation. Intended for editor/control threads only.
// Return empty for invalid or non-round-trippable designs.
inline std::string export_custom_theme(const CustomTheme& theme) {
    if(!valid_custom_theme(theme))return {};
    std::string out="version 1\nmax_mph "+std::to_string(theme.max_mph)+"\n";
    constexpr char hex[]="0123456789abcdef";
    for(std::size_t i=0;i<theme.count;++i){
        const auto& l=theme.layers[i];
        const char* kind=nullptr;
        unsigned args=0;
        switch(l.kind){
            case LayerKind::speed:kind="speed";args=1;break;
            case LayerKind::unit:kind="unit";args=1;break;
            case LayerKind::text:kind="text";args=1;break;
            case LayerKind::rectangle:kind="rect";args=2;break;
            case LayerKind::bar:kind="bar";args=2;break;
            case LayerKind::line:kind="line";args=3;break;
            case LayerKind::arc:kind="arc";args=4;break;
            case LayerKind::sweep:kind="sweep";args=4;break;
            case LayerKind::needle:kind="needle";args=4;break;
        }
        if(!kind)return {};
        out+=kind;
        auto number=[&](int n){out+=' ';out+=std::to_string(n);};
        number(l.x);number(l.y);
        const int values[]={l.a,l.b,l.c,l.d};
        for(unsigned j=0;j<args;++j)number(values[j]);
        out+=' ';
        for(int shift=28;shift>=0;shift-=4)out+=hex[(l.color>>shift)&15u];
        if(l.kind==LayerKind::text){
            const std::string_view label(l.text.data());
            if(theme_detail::trim(label)!=label)return {};
            out+=' ';out+=label;
        }
        out+='\n';
    }
    CustomTheme parsed;
    if(!parse_custom_theme(out,parsed))return {};
    return out;
}
} // namespace lards_speedo
