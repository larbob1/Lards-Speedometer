#include "lards_speedo/native_speed.hpp"
#include <iostream>
#include <limits>
using namespace lards_speedo;
int main(){
    int failures=0;
    auto check=[&](bool ok,const char* msg){if(!ok){++failures;std::cerr<<msg<<'\n';}};
    NativeSpeed speed;
    auto resolve=[](std::string_view name)->std::uint64_t{
        if(name=="PLAYER_PED_ID")return 1;
        if(name=="GET_VEHICLE_PED_IS_USING")return 2;
        if(name=="GET_ENTITY_SPEED")return 3;
        return 0;
    };
    auto signature=[](std::uint64_t id,unsigned a,unsigned r){
        return (id==1&&a==0&&r==2)||(id==2&&a==3&&r==2)||(id==3&&a==2&&r==1);
    };
    unsigned calls=0,fail=0;
    bool on_foot=false,no_ped=false;
    float value=20.0f;
    auto call=[&](std::uint64_t id,const std::uint64_t* args,unsigned a,std::uint64_t* ret,unsigned r){
        ++calls;
        if(!signature(id,a,r)||id==fail)return false;
        if(id==1){ret[0]=no_ped?0:11;ret[1]=no_ped?0:22;return args==nullptr;}
        if(id==2){ret[0]=on_foot?0:33;ret[1]=on_foot?0:44;return args[0]==11&&args[1]==22&&args[2]==0;}
        if(id==3){
            std::uint32_t bits;std::memcpy(&bits,&value,sizeof(bits));ret[0]=bits;
            return args[0]==33&&args[1]==44;
        }
        return false;
    };
    check(!speed.read(call).valid&&calls==0,"uninitialized makes no calls");
    check(speed.initialize(resolve,signature),"exact native signatures");
    auto sample=speed.read(call);
    check(sample.valid&&sample.in_vehicle&&sample.metres_per_second==20&&calls==3,"vehicle speed");
    check(make_display(sample,{}).speed==45,"mph conversion");
    on_foot=true;calls=0;sample=speed.read(call);
    check(sample.valid&&!sample.in_vehicle&&calls==2,"on foot skips speed");
    on_foot=false;no_ped=true;calls=0;
    check(!speed.read(call).valid&&calls==1,"missing player");
    no_ped=false;
    for(fail=1;fail<=3;++fail)check(!speed.read(call).valid,"native failure hidden");
    fail=0;
    for(auto invalid:{-1.0f,1001.0f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()}){
        value=invalid;check(!speed.read(call).valid,"invalid speed hidden");
    }
    value=0;check(speed.read(call).valid,"stopped vehicle valid");
    check(!speed.initialize(resolve,[](auto,auto,auto){return false;}),"signature mismatch refused");
    calls=0;check(!speed.read(call).valid&&calls==0,"disabled after mismatch");
    return failures?1:0;
}
