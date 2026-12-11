#include "lards_speedo/modsdk_speed.hpp"
void compile_modsdk_speed(const modsdk_api* api,modsdk_mod* self){
    lards_speedo::ModSdkSpeed reader;
    if(reader.initialize(api,self)) (void)reader.read();
}
