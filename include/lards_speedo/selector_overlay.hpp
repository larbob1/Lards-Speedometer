#pragma once
#include "controls.hpp"
#include <mutex>

namespace lards_speedo {
struct SelectorRow {
    std::array<char,72> label{}; // portable filename limit: 71 bytes plus NUL
    bool highlighted=false;
};
struct UiSnapshot {
    unsigned x_percent=95,y_percent=85,scale_percent=100,opacity_percent=100;
    bool selector_open=false,moving=false;
    std::array<char,160> conflict{};
    static constexpr std::size_t visible_rows=8;
    std::array<SelectorRow,visible_rows> rows{};
    std::size_t count=0,first=0,total=0;
    Viewport viewport(float width,float height) const noexcept {
        Preferences p;
        p.x_percent=x_percent;p.y_percent=y_percent;
        p.scale_percent=scale_percent;p.opacity_percent=opacity_percent;
        return viewport_for(p,width,height);
    }
};
// Control thread only. Snapshot owns its labels; catalog refresh cannot
// invalidate data the rendering thread is using.
inline UiSnapshot make_ui_snapshot(const Controls& controls,const Preferences& p,const ThemeCatalog* catalog=nullptr) noexcept {
    UiSnapshot result;
    result.x_percent=p.x_percent;result.y_percent=p.y_percent;
    result.scale_percent=p.scale_percent;result.opacity_percent=p.opacity_percent;
    result.moving=controls.moving();
    if(!controls.selector_open())return result;
    const auto& choices=controls.choices();
    const auto selected=controls.highlighted();
    if(choices.empty()||selected>=choices.size())return result;
    result.selector_open=true;result.total=choices.size();
    if(catalog&&!catalog->conflicts().empty()){
        const auto& names=catalog->conflicts();
        std::size_t offset=0;
        for(std::string_view part:{std::string_view("Rename case conflicts: "),std::string_view(names[0]),
            std::string_view(" / "),std::string_view(names[1])}){
            const auto size=std::min(part.size(),result.conflict.size()-1-offset);
            std::copy_n(part.begin(),size,result.conflict.begin()+offset);offset+=size;
        }
    }
    result.count=std::min(choices.size(),UiSnapshot::visible_rows);
    const auto desired=selected>result.count/2?selected-result.count/2:0;
    result.first=std::min(desired,choices.size()-result.count);
    for(std::size_t i=0;i<result.count;++i){
        const auto index=result.first+i;
        auto& row=result.rows[i];
        const auto& label=choices[index].label;
        std::copy_n(label.begin(),std::min(label.size(),row.label.size()-1),row.label.begin());
        row.highlighted=index==selected;
    }
    return result;
}
// One publisher and one rendering consumer. Retain the last complete UI
// snapshot when the control thread owns the lock; never block the renderer.
class UiMailbox {
public:
    void publish(const UiSnapshot& snapshot){
        std::lock_guard<std::mutex> lock(mutex_);
        snapshot_=snapshot;dirty_=true;
    }
    bool try_read(UiSnapshot& destination){
        std::unique_lock<std::mutex> lock(mutex_,std::try_to_lock);
        if(!lock.owns_lock()||!dirty_)return false;
        destination=snapshot_;dirty_=false;return true;
    }
    // Unlike try_read(), true means the destination is current even when
    // there was no new publication. False means the lock was unavailable.
    bool read_current(UiSnapshot& destination){
        std::unique_lock<std::mutex> lock(mutex_,std::try_to_lock);
        if(!lock.owns_lock())return false;
        if(dirty_){destination=snapshot_;dirty_=false;}
        return true;
    }
private:
    std::mutex mutex_;
    UiSnapshot snapshot_{};
    bool dirty_=true;
};
// The host must not capture modal input if the selector cannot be drawn.
inline bool usable_modal_viewport(float width,float height) noexcept {
    return std::isfinite(width)&&std::isfinite(height)&&width>=80&&height>=80;
}
inline bool selector_drawable(const UiSnapshot& ui,float width,float height) noexcept {
    return ui.selector_open&&ui.count>0&&ui.count<=ui.rows.size()&&
        usable_modal_viewport(width,height);
}
// Draw only the visible slice. Sink text_fit draws centered text with a
// maximum width, preserving long filenames. No file I/O, allocations or
// input processing in this dispatcher. Closed selector emits no commands.
template<class Sink>
void render_selector(const UiSnapshot& ui,float width,float height,Sink& sink){
    if(!selector_drawable(ui,width,height))return;
    constexpr float base_width=620,base_row=30,footer=34,pad=12;
    const float header=ui.conflict[0]?72.0f:42.0f;
    const float base_height=header+footer+base_row*static_cast<float>(ui.count);
    const float scale=std::min({1.0f,(width-16)/base_width,(height-16)/base_height});
    const float w=base_width*scale,h=base_height*scale;
    const float x=(width-w)*0.5f,y=(height-h)*0.5f;
    const auto text=[&](float offset,float size,std::uint32_t color,const char* value){
        sink.text_fit(x+w*0.5f,y+offset*scale,size*scale,color,value,w-2*pad*scale);
    };
    sink.rectangle(x,y,w,h,0x15191ff2u);
    text(21,20,0xffffffffu,"Lard's Speedo");
    if(ui.conflict[0])text(53,14,0xffbb66ffu,ui.conflict.data());
    for(std::size_t i=0;i<ui.count;++i){
        const float top=header+static_cast<float>(i)*base_row;
        if(ui.rows[i].highlighted)
            sink.rectangle(x+pad*scale,y+top*scale,w-2*pad*scale,(base_row-3)*scale,0x24546bffu);
        text(top+base_row*0.5f,17,0xffffffffu,ui.rows[i].label.data());
    }
    text(base_height-footer*0.5f,14,0xb4bdcaffu,"Up/Down: Navigate   Enter: Select   F11/Esc: Close");
}
} // namespace lards_speedo
