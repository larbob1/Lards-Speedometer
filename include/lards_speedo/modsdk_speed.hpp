#pragma once
#include "native_speed.hpp"
#include <modsdk/modsdk.h>
#include <cstddef>

namespace lards_speedo {
// Compile against the actual SDK header. The host owns this API and mod handle.
class ModSdkSpeed {
public:
    bool initialize(const modsdk_api* api,modsdk_mod* self){
        api_=nullptr;self_=nullptr;
        if(!api||!self||api->major!=1||api->minor<6||
            api->size<offsetof(modsdk_api,native_cells)+sizeof(api->native_cells)||
            !api->native_hash||!api->native_cells||!api->native_call)return false;
        if(!reader_.initialize(
            [&](const char* name){return api->native_hash(name);},
            [&](std::uint64_t hash,unsigned expected_a,unsigned expected_r){
                std::uint32_t a=0,r=0;
                return api->native_cells(hash,&a,&r)!=0&&a==expected_a&&r==expected_r;
            }))return false;
        api_=api;self_=self;return true;
    }
    Telemetry read() const {
        if(!api_)return {};
        return reader_.read([&](std::uint64_t hash,const std::uint64_t* args,unsigned a,std::uint64_t* ret,unsigned r){
            return api_->native_call(self_,hash,args,a,ret,r)==MODSDK_OK;
        });
    }
private:
    const modsdk_api* api_=nullptr;
    modsdk_mod* self_=nullptr;
    NativeSpeed reader_;
};
} // namespace lards_speedo
