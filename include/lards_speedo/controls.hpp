#pragma once
#include "runtime_preferences.hpp"
#include <array>
#include <vector>

namespace lards_speedo {
// Host adapter translates focused, documented key events into these actions.
// No OS polling, input hooks, rendering, or disk I/O in this model.
// F4 and F11 are discrete presses, never key-repeat events.
enum class ControlKey { f4, f11, up, down, left, right, enter, escape, focus_lost };
struct ControlResult { bool save=false; bool changed=false; };
struct ThemeChoice {
    std::string label;
    Theme builtin=Theme::minimal;
    std::string filename;
};
class Controls {
public:
    bool moving() const noexcept{return moving_;}
    bool selector_open() const noexcept{return open_;}
    std::size_t highlighted() const noexcept{return highlighted_;}
    const std::vector<ThemeChoice>& choices() const noexcept{return choices_;}

    // Single control-thread ownership. Refresh the catalog before an opening
    // F11 event, and persist on a returned save request, outside the render path.
    ControlResult handle(ControlKey key,Preferences& p,Bridge& bridge,const ThemeCatalog& catalog){
        if(key==ControlKey::focus_lost){
            const bool was_open=open_;
            open_=false;
            auto result=stop_moving();
            result.changed|=was_open;
            return result;
        }
        if(key==ControlKey::f11){
            // Opening can allocate. Complete it before ending movement so
            // a failed allocation cannot discard an outstanding save intent.
            if(open_)open_=false;
            else open_selector(p,catalog);
            auto result=stop_moving();
            result.changed=true; // opening or closing is itself a UI change
            return result;
        }
        if(open_){
            if(key==ControlKey::escape){open_=false;return {false,true};}
            if(key==ControlKey::up||key==ControlKey::down){
                const auto n=choices_.size();
                const auto previous=highlighted_;
                highlighted_=(highlighted_+(key==ControlKey::up?n-1:1))%n;
                return {false,highlighted_!=previous};
            }else if(key==ControlKey::enter){
                const auto& choice=choices_[highlighted_];
                const bool ok=choice.filename.empty()?
                    select_builtin(bridge,p,choice.builtin):
                    select_custom(bridge,p,catalog,choice.filename);
                if(ok){open_=false;return {true,true};}
                // A removed or invalid file leaves the active theme unchanged.
            }
            return {};
        }
        if(key==ControlKey::f4){
            if(moving_)return stop_moving();
            moving_=true;return {false,true};
        }
        if(moving_&&key==ControlKey::escape)return stop_moving();
        if(!moving_||!valid_preferences(p))return {};
        const auto x=p.x_percent,y=p.y_percent;
        switch(key){
            case ControlKey::left:if(p.x_percent>0)--p.x_percent;break;
            case ControlKey::right:if(p.x_percent<100)++p.x_percent;break;
            case ControlKey::up:if(p.y_percent>0)--p.y_percent;break;
            case ControlKey::down:if(p.y_percent<100)++p.y_percent;break;
            default:return {};
        }
        const bool changed=x!=p.x_percent||y!=p.y_percent;
        moved_|=changed;
        return {false,changed};
    }
private:
    ControlResult stop_moving() noexcept {
        const bool save=moved_, changed=moving_;moving_=false;moved_=false;return {save,changed};
    }
    void open_selector(const Preferences& p,const ThemeCatalog& catalog){
        std::vector<ThemeChoice> next;
        next.reserve(4+catalog.entries().size());
        constexpr std::array<Theme,4> builtins={Theme::digital_sport,Theme::classic_analog,Theme::minimal,Theme::vice_neon};
        for(auto t:builtins)next.push_back({std::string(theme_name(t)),t,{}});
        for(const auto& entry:catalog.entries())
            next.push_back({entry.filename,Theme::minimal,entry.filename});
        choices_.swap(next);
        highlighted_=0;
        for(std::size_t i=0;i<choices_.size();++i){
            const auto& c=choices_[i];
            if(c.filename.empty()&&c.builtin==p.display.theme)highlighted_=i;
            if(!c.filename.empty()&&c.filename==p.custom_filename){highlighted_=i;break;}
        }
        open_=true;
    }
    bool moving_=false,moved_=false,open_=false;
    std::size_t highlighted_=0;
    std::vector<ThemeChoice> choices_;
};
} // namespace lards_speedo
