#include "lards_speedo/selector_overlay.hpp"
#include <iostream>
#include <limits>
using namespace lards_speedo;
namespace fs=std::filesystem;
struct Recorder {
    unsigned rects=0,texts=0,highlights=0;
    bool geometry_ok=true,full_name=false;
    float width=0,height=0;
    void rectangle(float x,float y,float w,float h,std::uint32_t color){
        ++rects;if(color==0x24546bffu)++highlights;
        geometry_ok&=x>=0&&y>=0&&x+w<=width+0.01f&&y+h<=height+0.01f&&w>0&&h>0;
    }
    void text_fit(float x,float y,float size,std::uint32_t,const char* label,float max_width){
        ++texts;geometry_ok&=x>=0&&x<=width&&y>=0&&y<=height&&size>0&&max_width>0;
        if(std::string_view(label).size()==71)full_name=true;
    }
};
int main(){
    int failures=0;
    auto check=[&](bool ok,const char* msg){if(!ok){++failures;std::cerr<<msg<<'\n';}};
    const auto root=fs::temp_directory_path()/("speedo-overlay-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code ec;if(!fs::create_directory(root,ec)||ec)return 1;
    struct Cleanup{fs::path path;~Cleanup(){std::error_code e;fs::remove_all(path,e);}} cleanup{root};
    const std::string long_name=std::string(64,'z')+".speedo";
    for(int i=0;i<12;++i){std::ofstream f(root/("theme"+std::to_string(i)+".speedo"));f<<"version 1\nspeed 100 50 40 ffffffff\n";}
    {std::ofstream f(root/long_name);f<<"version 1\nspeed 100 50 40 ffffffff\n";}
    ThemeCatalog catalog;check(catalog.refresh(root)==CatalogStatus::ok,"catalog");
    Controls c;Bridge bridge;Preferences p;UiMailbox mailbox;UiSnapshot snapshot;
    auto event=[&](ControlKey k){return c.handle(k,p,bridge,catalog);};
    check(mailbox.try_read(snapshot)&&!snapshot.selector_open,"initial hidden");
    Recorder closed;closed.width=1920;closed.height=1080;render_selector(snapshot,1920,1080,closed);
    check(closed.rects==0&&closed.texts==0,"closed has no draw calls");
    event(ControlKey::f11);
    for(int i=0;i<14;++i)event(ControlKey::down);
    check(c.highlighted()==16,"last choice selected");
    mailbox.publish(make_ui_snapshot(c,p));
    check(mailbox.try_read(snapshot)&&snapshot.selector_open&&snapshot.count==8&&snapshot.total==17&&snapshot.first==9,"bounded visible slice");
    check(snapshot.rows[7].highlighted&&std::string_view(snapshot.rows[7].label.data())==long_name,"full filename retained");
    check(!mailbox.try_read(snapshot),"unchanged snapshot not copied");
    check(mailbox.read_current(snapshot)&&snapshot.selector_open&&snapshot.rows[7].highlighted,
        "unchanged snapshot remains current");
    mailbox.publish(UiSnapshot{});
    check(mailbox.read_current(snapshot)&&!snapshot.selector_open&&!snapshot.moving,
        "current reader receives closed UI after recovery");
    mailbox.publish(make_ui_snapshot(c,p));
    check(mailbox.read_current(snapshot)&&snapshot.selector_open,
        "current reader receives next publication");
    check(selector_drawable(snapshot,1920,1080),"valid selector permits drawing");
    auto malformed=snapshot;malformed.count=0;
    check(!selector_drawable(malformed,1920,1080),"empty selector cannot acquire input");
    malformed.count=malformed.rows.size()+1;
    check(!selector_drawable(malformed,1920,1080),"oversized selector cannot acquire input");
    malformed=snapshot;malformed.selector_open=false;
    check(!selector_drawable(malformed,1920,1080),"closed selector cannot acquire input");
    Recorder r;r.width=1920;r.height=1080;render_selector(snapshot,r.width,r.height,r);
    check(r.rects==2&&r.texts==10&&r.highlights==1&&r.geometry_ok&&r.full_name,"bounded renderer and full name");
    Recorder tiny;tiny.width=100;tiny.height=80;render_selector(snapshot,tiny.width,tiny.height,tiny);
    check(tiny.geometry_ok&&tiny.texts==10,"small viewport fits");
    const float nan=std::numeric_limits<float>::quiet_NaN();
    const float inf=std::numeric_limits<float>::infinity();
    check(usable_modal_viewport(80,80)&&usable_modal_viewport(1920,1080),
        "minimum usable and normal viewports permit modal interaction");
    for(const auto& dims:std::array<std::array<float,2>,8>{{
        {{0,1080}},{{1920,0}},{{79,80}},{{80,79}},{{-1,80}},
        {{nan,1080}},{{1920,nan}},{{1920,inf}}
    }}){
        check(!usable_modal_viewport(dims[0],dims[1]),"invalid display must refuse modal capture");
        check(!selector_drawable(snapshot,dims[0],dims[1]),"invalid viewport refuses selector drawing");
        Recorder invalid;render_selector(snapshot,dims[0],dims[1],invalid);
        check(invalid.texts==0&&invalid.rects==0,"invalid viewport emits no selector draws");
    }
    event(ControlKey::escape);event(ControlKey::f4);event(ControlKey::left);
    mailbox.publish(make_ui_snapshot(c,p));
    check(mailbox.try_read(snapshot)&&!snapshot.selector_open&&snapshot.moving&&snapshot.x_percent==94,"movement snapshot updated");
    check(snapshot.viewport(1920,1080).x==viewport_for(p,1920,1080).x,"position applied");
    return failures?1:0;
}
