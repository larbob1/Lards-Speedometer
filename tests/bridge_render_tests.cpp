#include "lards_speedo/bridge.hpp"
#include "lards_speedo/render.hpp"
#include <iostream>
#include <future>
#include <thread>

namespace lards_speedo {
struct BridgeTestAccess {
    static void hold(Bridge& bridge,std::promise<void>& locked,std::future<void>& release){
        std::lock_guard<std::mutex> lock(bridge.mutex_);
        locked.set_value();
        release.wait();
    }
};
}

using namespace lards_speedo;
using namespace std::chrono_literals;
struct Sink {
    unsigned lines=0, rectangles=0, arcs=0, texts=0;
    float x=0,y=0,size=0;
    std::uint32_t color=0;
    void line(float,float,float,float,float,std::uint32_t){++lines;}
    void rectangle(float,float,float,float,std::uint32_t){++rectangles;}
    void arc(float,float,float,float,float,float,std::uint32_t){++arcs;}
    void text(float xx,float yy,float ss,std::uint32_t cc,const char*){++texts;x=xx;y=yy;size=ss;color=cc;}
};
int main(){
    int failures=0;
    auto check=[&](bool ok,const char* msg){if(!ok){++failures;std::cerr<<msg<<'\n';}};
    Bridge b;
    Bridge::Time t{};
    unsigned reads=0;
    auto read=[&]{++reads;return Telemetry{20,true,true};};
    b.tick(t,read); b.tick(t+49ms,read);
    check(reads==1,"sample rate limit");
    b.tick(t+50ms,read);
    check(reads==2,"sample due");
    Sink s;
    render(b.frame(t+50ms),{10,20,2,0.5f},s);
    check(s.texts==2 && s.x==210 && s.y==204 && s.size==24,"transformed minimal layout");
    check((s.color&255u)==128,"opacity");
    Sink stale;
    render(b.frame(t+300ms),{},stale);
    check(stale.texts==0,"stale display");
    b.tick(t+350ms,read);
    Settings settings;settings.theme=Theme::vice_neon;b.set_settings(settings);
    Sink neon;
    render(b.frame(t+350ms),{},neon);
    check(neon.texts==3 && neon.rectangles==2,"neon labels, bar background and continuous fill");
    settings.theme=Theme::classic_analog;b.set_settings(settings);
    Sink analog;
    render(b.frame(t+350ms),{},analog);
    check(analog.lines==12 && analog.arcs==1 && analog.texts==2,"analog commands");
    settings.theme=Theme::digital_sport;b.set_settings(settings);
    Sink sport;
    render(b.frame(t+350ms),{},sport);
    check(sport.arcs==2 && sport.texts==2,"sport commands");
    Sink hidden;
    render(b.frame(t+350ms),{0,0,1,0},hidden);
    check(hidden.arcs==0 && hidden.texts==0,"zero opacity");
    b.tick(t+400ms,[]{return Telemetry{};});
    check(b.frame(t+400ms).count==0,"failed query hides");
    CustomTheme custom;
    check(parse_custom_theme("version 1\nspeed 100 50 30 ffffffff\ntext 100 80 12 ff80bdff CUSTOM\n",custom),"parse custom");
    check(b.set_custom_theme(custom),"activate custom");
    b.tick(t+450ms,read);
    const auto& custom_frame=b.frame(t+450ms);
    check(custom_frame.count==2 && std::string_view(custom_frame.commands[1].label.data())=="CUSTOM","custom overrides preset");
    CustomTheme invalid;
    check(!b.set_custom_theme(invalid),"reject invalid custom");
    check(std::string_view(b.frame(t+451ms).commands[1].label.data())=="CUSTOM","invalid selection preserves valid theme");
    CustomTheme alternate;
    check(parse_custom_theme("version 1\nspeed 100 50 30 ffffffff\ntext 100 80 12 ffffffff REPLACEMENT\n",alternate),"parse replacement");
    check(b.set_custom_theme(alternate),"replace theme");
    check(std::string_view(b.frame(t+452ms).commands[1].label.data())=="REPLACEMENT","same speed invalidates cached layout");
    settings.enabled=false;b.set_settings(settings);
    check(b.frame(t+453ms).count==0,"custom disabled");
    settings.enabled=true;settings.unit=Unit::kmh;b.set_settings(settings);
    check(std::string_view(b.frame(t+454ms).commands[0].label.data())=="72","custom metric speed");
    check(b.frame(t+700ms).count==0,"custom stale hidden");
    b.tick(t+750ms,[]{return Telemetry{0,false,true};});
    check(b.frame(t+750ms).count==0,"custom on foot hidden");
    b.clear_custom_theme();
    b.tick(t+800ms,read);
    Sink restored;
    render(b.frame(t+800ms),{},restored);
    check(restored.arcs==2 && restored.texts==2,"restore selected built-in");
    // A different thread owns the publication lock while rendering proceeds.
    Bridge contended;
    contended.tick(t,read);
    check(contended.frame(t).count>0,"initial visible frame");
    std::promise<void> locked,release;
    auto locked_future=locked.get_future();
    auto release_future=release.get_future();
    std::thread producer([&]{BridgeTestAccess::hold(contended,locked,release_future);});
    locked_future.wait();
    check(contended.frame(t+49ms).count>0,"contention retains fresh drawing");
    check(contended.frame(t+250ms).count==0,"contention does not keep stale telemetry visible");
    release.set_value();
    producer.join();
    contended.tick(t+300ms,read);
    check(contended.frame(t+300ms).count>0,"fresh publication restores drawing");
    Bridge recovering;
    recovering.tick(t,read);
    check(recovering.frame(t).count>0,"visible before query exception");
    bool threw=false;
    try{recovering.tick(t+50ms,[]()->Telemetry{throw 1;});}
    catch(int){threw=true;}
    check(threw,"query exception reaches adapter recovery");
    check(recovering.frame(t+50ms).count==0,"query exception invalidates prior telemetry");
    recovering.tick(t+51ms,read);
    check(recovering.frame(t+51ms).count>0,"first recovery sample is not throttled");
    return failures?1:0;
}
