#include "lards_speedo/bridge.hpp"
#include "lards_speedo/render.hpp"
#include <chrono>
#include <iostream>
#include <array>
#include <algorithm>
#include <iomanip>

using namespace lards_speedo;
using Clock=std::chrono::steady_clock;
// CPU-only dispatch proxy. Does not measure ImGui, native calls, GPU or FPS.
struct CountingSink {
    std::uint64_t count=0;
    double checksum=0;
    void line(float x,float y,float a,float b,float w,std::uint32_t c){++count;checksum+=x+y+a+b+w+(c&255);}
    void rectangle(float x,float y,float w,float h,std::uint32_t c){++count;checksum+=x+y+w+h+(c&255);}
    void arc(float x,float y,float r,float a,float b,float w,std::uint32_t c){++count;checksum+=x+y+r+a+b+w+(c&255);}
    void text(float x,float y,float size,std::uint32_t c,const char* value){++count;checksum+=x+y+size+(c&255)+value[0];}
};
int main(){
    constexpr unsigned frames=200000,trials=5;
    constexpr std::array<Theme,4> themes={Theme::minimal,Theme::digital_sport,Theme::classic_analog,Theme::vice_neon};
    CustomTheme worst;
    if(!parse_custom_theme("version 1\nspeed 100 50 30 ffffffff\n",worst))return 1;
    while(worst.count<worst.layers.size())
        worst.layers[worst.count++]={LayerKind::sweep,100,65,48,135,270,2,0x39d9ffffu,{}};
    std::cout<<"CPU-only synthetic benchmark; nanoseconds/frame, median of five trials\n";
    for(unsigned mode=0;mode<6;++mode){
        std::array<double,trials> times{};
        std::uint64_t commands=0;
        double checksum=0;
        for(unsigned run=0;run<trials;++run){
            Bridge b;
            Settings settings;
            settings.enabled=mode!=0;
            if(mode>=1&&mode<=4)settings.theme=themes[mode-1];
            if(!b.configure(settings,mode==5?&worst:nullptr))return 2;
            CountingSink sink;
            unsigned calls=0;
            const auto base=Bridge::Time{};
            const auto start=Clock::now();
            for(unsigned i=0;i<frames;++i){
                const auto t=base+std::chrono::milliseconds(10ULL*i);
                b.tick(t,[&]{++calls;return Telemetry{double(i%200)*0.44704,true,true};});
                render(b.frame(t),{0,0,1,1},sink);
            }
            const auto end=Clock::now();
            if(calls!=frames/5||(mode==0?sink.count!=0:sink.count==0))return 3;
            times[run]=std::chrono::duration<double,std::nano>(end-start).count()/frames;
            commands=sink.count;checksum+=sink.checksum;
        }
        std::sort(times.begin(),times.end());
        const auto name=mode==0?std::string_view("hidden"):mode==5?std::string_view("32-layer custom"):theme_name(themes[mode-1]);
        std::cout<<name<<": "<<std::fixed<<std::setprecision(1)<<times[trials/2]<<" ns/frame; "<<commands<<" commands; checksum "<<checksum<<'\n';
    }
}
