#pragma once
#include "core.hpp"
#include <array>
#include <cstring>

namespace lards_speedo {
// Read-only adapter for the documented ModSDK 1.6 native-cell convention.
// The caller supplies name resolution, signature lookup, and a checked call.
// No raw game addresses, guessed hashes, or gameplay writes.
class NativeSpeed {
public:
    template<class Resolve,class Signature>
    bool initialize(Resolve&& resolve,Signature&& signature){
        ready_=false;
        ped_=resolve("PLAYER_PED_ID");
        vehicle_=resolve("GET_VEHICLE_PED_IS_USING");
        speed_=resolve("GET_ENTITY_SPEED");
        ready_=ped_&&vehicle_&&speed_&&
            signature(ped_,0u,2u)&&signature(vehicle_,3u,2u)&&signature(speed_,2u,1u);
        return ready_;
    }
    bool ready() const noexcept{return ready_;}
    // Call only from a supported script tick. Call returns true on success.
    template<class Call>
    Telemetry read(Call&& call) const {
        if(!ready_)return {};
        std::array<std::uint64_t,2> ped{},vehicle{};
        if(!call(ped_,nullptr,0u,ped.data(),2u)||!(ped[0]||ped[1]))return {};
        const std::array<std::uint64_t,3> args{ped[0],ped[1],0};
        if(!call(vehicle_,args.data(),3u,vehicle.data(),2u))return {};
        if(!(vehicle[0]||vehicle[1]))return {0,false,true};
        std::uint64_t result=0;
        if(!call(speed_,vehicle.data(),2u,&result,1u))return {};
        const auto bits=static_cast<std::uint32_t>(result);
        float value=0;
        static_assert(sizeof(value)==sizeof(bits),"32-bit native float required");
        std::memcpy(&value,&bits,sizeof(value));
        if(!std::isfinite(value)||value<0||value>1000)return {};
        return {value,true,true};
    }
private:
    std::uint64_t ped_=0,vehicle_=0,speed_=0;
    bool ready_=false;
};
} // namespace lards_speedo
