#include "lards_speedo/io_worker.hpp"
#include <iostream>
using namespace lards_speedo;
using namespace std::chrono_literals;
namespace fs=std::filesystem;

int main(){
    const auto root=fs::temp_directory_path()/("speedo-worker-"+std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code ec;
    if(!fs::create_directory(root,ec)||ec)return 1;
    struct Cleanup{fs::path root;~Cleanup(){std::error_code e;fs::remove_all(root,e);}} cleanup{root};
    IoWorker worker(root);
    auto submit=[&](const IoWorker::Request& request){
        const auto deadline=std::chrono::steady_clock::now()+5s;
        do{
            if(worker.try_submit(request))return true;
            std::this_thread::sleep_for(1ms);
        }while(std::chrono::steady_clock::now()<deadline);
        return false;
    };
    auto take=[&]()->std::optional<IoWorker::Result>{
        const auto deadline=std::chrono::steady_clock::now()+5s;
        do{
            if(auto result=worker.try_take())return result;
            std::this_thread::sleep_for(1ms);
        }while(std::chrono::steady_clock::now()<deadline);
        return std::nullopt;
    };
    Preferences preferences;preferences.x_percent=42;
    IoWorker::Request save{IoWorker::Kind::save,1,preferences};
    if(!submit(save))return 2;
    preferences.x_percent=13;save.preferences=preferences;
    if(worker.try_submit(save))return 3; // outstanding until result consumed
    auto result=take();
    if(!result||result->id!=1||!result->saved)return 4;
    Preferences loaded;
    if(load_runtime_preferences(root,loaded)!=ConfigResult::ok||loaded.x_percent!=42)return 5;
    fs::create_directory(root/"themes");
    {std::ofstream file(root/"themes"/"Valid.speedo");file<<"version 1\nspeed 100 50 40 ffffffff\n";}
    if(!submit({IoWorker::Kind::refresh,2,{}}))return 6;
    result=take();
    if(!result||result->id!=2||result->status!=CatalogStatus::ok||!result->catalog.find("Valid.speedo"))return 7;
    fs::remove(root/"speedo.conf");fs::create_directory(root/"speedo.conf");
    if(!submit({IoWorker::Kind::save,3,preferences}))return 8;
    result=take();
    if(!result||result->id!=3||result->saved)return 9;
    fs::remove(root/"speedo.conf");
    if(!submit({IoWorker::Kind::save,4,preferences}))return 10;
    worker.stop();
    result=worker.try_take();
    if(!result||result->id!=4||!result->saved||worker.try_submit(save))return 11;
    if(load_runtime_preferences(root,loaded)!=ConfigResult::ok||loaded.x_percent!=13)return 12;
    return 0;
}
