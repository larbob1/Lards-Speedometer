#pragma once
#include "layout.hpp"
#include <system_error>

namespace lards_speedo {
enum class LayerKind : std::uint8_t { speed, unit, text, rectangle, bar, line, arc, sweep, needle };
struct Layer {
    LayerKind kind{};
    int x{}, y{}, a{}, b{}, c{}, d{};
    std::uint32_t color{};
    std::array<char,16> text{};
};
struct CustomTheme {
    unsigned max_mph=200;
    std::array<Layer,32> layers{};
    std::size_t count{};
};
namespace theme_detail {
inline bool between(int n,int lo,int hi) noexcept {return n>=lo&&n<=hi;}
inline bool point(int x,int y) noexcept {return between(x,0,200)&&between(y,0,120);}
inline bool label_valid(const Layer& l) noexcept {
    bool ended=false;
    for(char ch:l.text) {
        if(ch==0) {ended=true;continue;}
        if(ended||ch<32||ch>126)return false;
    }
    return ended&&l.text[0]!=0;
}
inline bool layer_valid(const Layer& l) noexcept {
    if(!point(l.x,l.y))return false;
    switch(l.kind) {
    case LayerKind::text:
        if(!label_valid(l))return false;
        [[fallthrough]];
    case LayerKind::speed: case LayerKind::unit:
        return between(l.a,6,80);
    case LayerKind::rectangle: case LayerKind::bar:
        return between(l.a,1,200-l.x)&&between(l.b,1,120-l.y);
    case LayerKind::line:
        return point(l.a,l.b)&&between(l.c,1,12);
    case LayerKind::arc: case LayerKind::sweep: case LayerKind::needle:
        return between(l.a,1,100)&&between(l.b,-360,720)&&
            between(l.c,1,360)&&between(l.d,1,12);
    }
    return false;
}
inline std::string_view trim(std::string_view s) noexcept {
    const auto first=s.find_first_not_of(" \t\r");
    if(first==std::string_view::npos)return {};
    return s.substr(first,s.find_last_not_of(" \t\r")-first+1);
}
inline std::string_view token(std::string_view& s) noexcept {
    s=trim(s);const auto end=s.find_first_of(" \t\r");
    const auto result=s.substr(0,end);
    s=end==std::string_view::npos?std::string_view{}:s.substr(end);
    return result;
}
template<class T>
inline bool number(std::string_view s,T& value,int base=10) noexcept {
    if(s.empty())return false;
    const auto r=std::from_chars(s.data(),s.data()+s.size(),value,base);
    return r.ec==std::errc{}&&r.ptr==s.data()+s.size();
}
}
inline bool valid_custom_theme(const CustomTheme& theme) noexcept {
    if(theme.count==0||theme.count>theme.layers.size()||theme.max_mph<10||theme.max_mph>1000)return false;
    bool speed=false;
    for(std::size_t i=0;i<theme.count;++i){
        if(!theme_detail::layer_valid(theme.layers[i]))return false;
        speed|=theme.layers[i].kind==LayerKind::speed;
    }
    return speed;
}
// Parse a small versioned plain-text format. No file paths, code or external assets.
// Failure leaves output unchanged. Parse once, outside the render callback.
inline bool parse_custom_theme(std::string_view input,CustomTheme& output) noexcept {
    using namespace theme_detail;
    if(input.size()>8192)return false;
    CustomTheme candidate;
    bool version=false,range=false;
    while(!input.empty()){
        const auto end=input.find('\n');
        auto s=trim(input.substr(0,end));
        input=end==std::string_view::npos?std::string_view{}:input.substr(end+1);
        if(s.empty()||s.front()=='#')continue;
        const auto k=token(s);
        if(!version){
            if(k!="version"||token(s)!="1"||!trim(s).empty())return false;
            version=true;continue;
        }
        if(k=="max_mph"){
            if(range||candidate.count||!number(token(s),candidate.max_mph)||!trim(s).empty())return false;
            range=true;continue;
        }
        if(candidate.count>=candidate.layers.size())return false;
        Layer l;
        int args=0;
        if(k=="speed"){l.kind=LayerKind::speed;args=1;}
        else if(k=="unit"){l.kind=LayerKind::unit;args=1;}
        else if(k=="text"){l.kind=LayerKind::text;args=1;}
        else if(k=="rect"){l.kind=LayerKind::rectangle;args=2;}
        else if(k=="bar"){l.kind=LayerKind::bar;args=2;}
        else if(k=="line"){l.kind=LayerKind::line;args=3;}
        else if(k=="arc"){l.kind=LayerKind::arc;args=4;}
        else if(k=="sweep"){l.kind=LayerKind::sweep;args=4;}
        else if(k=="needle"){l.kind=LayerKind::needle;args=4;}
        else return false;
        if(!number(token(s),l.x)||!number(token(s),l.y))return false;
        int* values[]={&l.a,&l.b,&l.c,&l.d};
        for(int i=0;i<args;++i)if(!number(token(s),*values[i]))return false;
        const auto col=token(s);
        if(col.size()!=8||!number(col,l.color,16))return false;
        s=trim(s);
        if(l.kind==LayerKind::text){
            if(s.empty()||s.size()>=l.text.size())return false;
            std::copy(s.begin(),s.end(),l.text.begin());
        }else if(!s.empty())return false;
        if(!layer_valid(l))return false;
        candidate.layers[candidate.count++]=l;
    }
    if(!version||!valid_custom_theme(candidate))return false;
    output=candidate;return true;
}
// The caller must only activate a validated theme. This function still bounds
// iteration and refuses malformed in-memory themes. One layer <= one command.
inline Layout make_custom_layout(const Display& display,const CustomTheme& theme) noexcept {
    Layout out{};
    if(!display.visible||!valid_custom_theme(theme))return out;
    const float limit=static_cast<float>(theme.max_mph)*(display.unit==Unit::kmh?1.609344f:1.0f);
    const float fraction=std::min(1.0f,static_cast<float>(display.speed)/limit);
    constexpr float rad=3.14159265358979323846f/180.0f;
    std::array<char,16> digits{};
    const auto result=std::to_chars(digits.data(),digits.data()+digits.size()-1,display.speed);
    const std::string_view speed(digits.data(),static_cast<std::size_t>(result.ptr-digits.data()));
    for(std::size_t i=0;i<theme.count;++i){
        const auto& l=theme.layers[i];
        const float x=static_cast<float>(l.x),y=static_cast<float>(l.y),a=static_cast<float>(l.a),
            b=static_cast<float>(l.b),c=static_cast<float>(l.c),d=static_cast<float>(l.d);
        switch(l.kind){
        case LayerKind::speed:label(out,x,y,a,l.color,speed);break;
        case LayerKind::unit:label(out,x,y,a,l.color,unit_label(display.unit));break;
        case LayerKind::text:label(out,x,y,a,l.color,l.text.data());break;
        case LayerKind::rectangle:out.add({Primitive::rectangle,x,y,a,b,0,1,l.color,{}});break;
        case LayerKind::bar:
            if(fraction>0)out.add({Primitive::rectangle,x,y,a*fraction,b,0,1,l.color,{}});
            break;
        case LayerKind::line:line(out,x,y,a,b,c,l.color);break;
        case LayerKind::arc:out.add({Primitive::arc,x,y,a,b,b+c,d,l.color,{}});break;
        case LayerKind::sweep:
            if(fraction>0)out.add({Primitive::arc,x,y,a,b,b+c*fraction,d,l.color,{}});
            break;
        case LayerKind::needle:{
            const float angle=(b+c*fraction)*rad;
            line(out,x,y,x+a*std::cos(angle),y+a*std::sin(angle),d,l.color);
            break;
        }
        }
    }
    return out;
}
} // namespace lards_speedo
