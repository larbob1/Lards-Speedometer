#include "lards_speedo/modsdk_speed.hpp"
#include "lards_speedo/modsdk_compat.hpp"
#include <iostream>
#include <type_traits>
#include <utility>

using namespace lards_speedo;
// Stand-in identity only; the real loader owns its opaque mod handles.
struct modsdk_mod {int tag;};
namespace {
modsdk_mod identity{1};
unsigned calls=0;
int fail_at=0;
bool on_foot=false;
bool bad_signature=false;
std::uint64_t resolve(const char* name){
    const std::string_view n(name);
    if(n=="PLAYER_PED_ID")return 1;
    if(n=="GET_VEHICLE_PED_IS_USING")return 2;
    if(n=="GET_ENTITY_SPEED")return 3;
    return 0;
}
int cells(std::uint64_t id,std::uint32_t* a,std::uint32_t* r){
    if(!a||!r||id<1||id>3)return 0;
    *a=id==1?0:id==2?3:2;
    *r=id==3?1:2;
    if(bad_signature&&id==2)*a=1;
    return 1;
}
int call(modsdk_mod* self,std::uint64_t id,const std::uint64_t* a,
         std::uint32_t ac,std::uint64_t* r,std::uint32_t rc){
    ++calls;
    if(self!=&identity||!r)return MODSDK_E_ARGUMENT;
    if(int(id)==fail_at)return MODSDK_E_REFUSED;
    if(id==1&&ac==0&&rc==2&&!a){r[0]=11;r[1]=22;return MODSDK_OK;}
    if(id==2&&ac==3&&rc==2&&a&&a[0]==11&&a[1]==22&&a[2]==0){
        r[0]=on_foot?0:33;r[1]=on_foot?0:44;return MODSDK_OK;
    }
    if(id==3&&ac==2&&rc==1&&a&&a[0]==33&&a[1]==44){
        float speed=20;std::uint32_t bits=0;
        std::memcpy(&bits,&speed,sizeof(bits));r[0]=bits;return MODSDK_OK;
    }
    return MODSDK_E_ARGUMENT;
}
}
int main(){
    // Check the exact pinned header, not a recreated SDK ABI.
    static_assert(std::is_void_v<decltype(std::declval<modsdk_api>().overlay_capture_input(nullptr,0))>,
                  "Review capture handling if the SDK changes its return type");
    modsdk_api api{};
    api.size=sizeof(api);api.major=1;api.minor=6;
    api.native_hash=resolve;api.native_cells=cells;api.native_call=call;
    ModSdkSpeed adapter;
    if(adapter.read().valid||calls!=0)return 1;
    if(!adapter.initialize(&api,&identity))return 2;
    const auto sample=adapter.read();
    if(!sample.valid||!sample.in_vehicle||sample.metres_per_second!=20||calls!=3)return 3;
    on_foot=true;calls=0;
    const auto foot=adapter.read();
    if(!foot.valid||foot.in_vehicle||calls!=2)return 4;
    on_foot=false;
    for(fail_at=1;fail_at<=3;++fail_at)if(adapter.read().valid)return 5;
    fail_at=0;
    auto invalid=api;invalid.size=offsetof(modsdk_api,native_cells);
    if(adapter.initialize(&invalid,&identity))return 6;
    calls=0;if(adapter.read().valid||calls!=0)return 7;
    invalid=api;invalid.size=sizeof(api.size);
    if(adapter.initialize(&invalid,&identity))return 8;
    invalid=api;invalid.minor=5;
    if(adapter.initialize(&invalid,&identity))return 9;
    invalid=api;invalid.major=2;
    if(adapter.initialize(&invalid,&identity))return 10;
    invalid=api;invalid.native_call=nullptr;
    if(adapter.initialize(&invalid,&identity))return 11;
    if(adapter.initialize(&api,nullptr)||adapter.initialize(nullptr,&identity))return 12;
    bad_signature=true;if(adapter.initialize(&api,&identity))return 13;
    calls=0;if(adapter.read().valid||calls!=0)return 14;
    bad_signature=false;if(!adapter.initialize(&api,&identity)||!adapter.read().valid)return 15;
    modsdk_game game{};
    game.size=sizeof(game);game.host="larp";game.build="1794606036";
    if(!supported_modsdk_game(&game))return 16;
    game.host="darner";if(!supported_modsdk_game(&game))return 17;
    game.host="unknown";if(supported_modsdk_game(&game))return 18;
    game.host=nullptr;if(supported_modsdk_game(&game))return 19;
    game.host="larp";game.build="unknown";if(supported_modsdk_game(&game))return 20;
    game.build=nullptr;if(supported_modsdk_game(&game))return 21;
    game.build="1794606036";game.size=offsetof(modsdk_game,host);
    if(supported_modsdk_game(&game)||supported_modsdk_game(nullptr))return 22;
    game.size=offsetof(modsdk_game,build);
    if(supported_modsdk_game(&game))return 23;
    using Compatibility=GameCompatibility;
    if(classify_modsdk_game(nullptr)!=Compatibility::missing_game)return 24;
    if(classify_modsdk_game(&game)!=Compatibility::incomplete_game)return 25;
    game.size=sizeof(game);game.host=nullptr;
    if(classify_modsdk_game(&game)!=Compatibility::missing_host)return 26;
    game.host="";
    if(classify_modsdk_game(&game)!=Compatibility::missing_host)return 27;
    game.host="unknown";
    if(classify_modsdk_game(&game)!=Compatibility::unsupported_host)return 28;
    game.host="larp";game.build=nullptr;
    if(classify_modsdk_game(&game)!=Compatibility::missing_build)return 29;
    game.build="";
    if(classify_modsdk_game(&game)!=Compatibility::missing_build)return 30;
    game.build="unknown";
    if(classify_modsdk_game(&game)!=Compatibility::unsupported_build)return 31;
    game.build="1794606036";
    if(classify_modsdk_game(&game)!=Compatibility::supported||
       modsdk_game_rejection(Compatibility::supported)!=nullptr)return 32;
    for(auto result:{Compatibility::missing_game,Compatibility::incomplete_game,
                     Compatibility::missing_host,Compatibility::missing_build,
                     Compatibility::unsupported_host,Compatibility::unsupported_build}){
        const auto* message=modsdk_game_rejection(result);
        if(!message||!*message)return 33;
        for(auto other:{Compatibility::missing_game,Compatibility::incomplete_game,
                        Compatibility::missing_host,Compatibility::missing_build,
                        Compatibility::unsupported_host,Compatibility::unsupported_build}){
            if(other!=result&&std::strcmp(message,modsdk_game_rejection(other))==0)return 34;
        }
    }
    std::cout<<"Pinned SDK adapter tests passed\n";
}
