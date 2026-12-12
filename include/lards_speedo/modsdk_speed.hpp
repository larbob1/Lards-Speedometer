#pragma once
#include "native_speed.hpp"
#include <modsdk/modsdk.h>
#include <cstddef>
#include <algorithm>

namespace lards_speedo {
// Compile against the actual SDK header. The host owns this API and mod handle.
class ModSdkSpeed {
public:
    bool initialize(const modsdk_api* api,modsdk_mod* self){
        api_=nullptr;self_=nullptr;
        // Guard every member read; do not assume the newest field is last.
        constexpr auto version_end=std::max({
            offsetof(modsdk_api,major)+sizeof(api->major),
            offsetof(modsdk_api,minor)+sizeof(api->minor)});
        constexpr auto native_end=std::max({
            offsetof(modsdk_api,native_hash)+sizeof(api->native_hash),
            offsetof(modsdk_api,native_cells)+sizeof(api->native_cells),
            offsetof(modsdk_api,native_call)+sizeof(api->native_call)});
        if(!api||!self||api->size<version_end||
            api->major!=1||api->minor<6||api->size<native_end||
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
