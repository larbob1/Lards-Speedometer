#include "lards_speedo/theme_catalog.hpp"
#include "lards_speedo/bridge.hpp"
#include "lards_speedo/selector_overlay.hpp"
#include <iostream>
#include <chrono>

using namespace lards_speedo;
namespace fs=std::filesystem;
int main(){
    int failures=0;
    auto check=[&](bool ok,const char* msg){if(!ok){++failures;std::cerr<<msg<<'\n';}};
    const auto root=fs::temp_directory_path()/("speedo-catalog-"+std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code ec;
    if(!fs::create_directory(root,ec)||ec)return 1;
    struct Cleanup{fs::path root;~Cleanup(){std::error_code e;fs::remove_all(root,e);}} cleanup{root};
    const auto themes=root/"themes";
    ThemeCatalog catalog;
    check(catalog.refresh(themes)==CatalogStatus::missing&&catalog.entries().empty(),"missing directory");
    fs::create_directory(themes);
    const std::string valid="version 1\nspeed 100 50 40 ffffffff\ntext 100 80 12 ffffffff COMMUNITY\n";
    auto write=[&](const fs::path& path,const std::string& data){std::ofstream f(path,std::ios::binary);f<<data;return bool(f);};
    check(write(themes/"Community.speedo",valid),"write fixture");
    check(write(themes/"broken.speedo","version 2"),"invalid fixture");
    check(write(themes/"large.speedo",std::string(8193,'x')),"oversized fixture");
    check(write(themes/"ignore.txt",valid),"wrong extension fixture");
    fs::create_directory(themes/"nested.speedo");
    check(write(themes/"nested.speedo"/"hidden.speedo",valid),"nested fixture");
    check(write(root/"outside.speedo",valid),"outside fixture");
    fs::create_symlink(root/"outside.speedo",themes/"linked.speedo",ec);
    const bool symlink_created=!ec;
    check(catalog.refresh(themes)==CatalogStatus::ok,"scan succeeds");
    check(catalog.entries().size()==1&&catalog.find("Community.speedo"),"only valid top-level theme");
    check(catalog.rejected_count()==2,"invalid and oversized themes counted");
    if(symlink_created)check(!catalog.find("linked.speedo"),"symlink ignored");
    for(auto name:{"../x.speedo","a/b.speedo","a\\b.speedo","CON.speedo","com1.speedo","a.b.speedo","a.exe","a speedo.speedo"})
        check(!valid_theme_filename(name),"unsafe filename rejected");
    check(valid_theme_filename("Neon-1_2.speedo"),"portable filename accepted");
    // Distinct case variants can coexist only on case-sensitive filesystems.
    check(write(themes/"community.speedo",valid),"write case variant");
    if(!fs::equivalent(themes/"Community.speedo",themes/"community.speedo")){
        check(catalog.refresh(themes)==CatalogStatus::name_conflict,"case conflict status");
        check(catalog.conflicts().size()==2&&catalog.entries().empty(),"conflicting names reported");
        Controls controls;Preferences preferences;Bridge test_bridge;
        controls.handle(ControlKey::f11,preferences,test_bridge,catalog);
        const auto ui=make_ui_snapshot(controls,preferences,&catalog);
        const std::string_view warning(ui.conflict.data());
        check(warning.find("Community.speedo")!=warning.npos&&warning.find("community.speedo")!=warning.npos,
            "selector displays conflicting names");
        check(write(themes/"community.speedo","version 2"),"malformed case variant");
        check(catalog.refresh(themes)==CatalogStatus::name_conflict&&catalog.entries().empty(),
            "malformed alias still blocks conflicting valid filename");
        check(catalog.rejected_count()==3&&catalog.conflicts().size()==2,"both diagnostics retained");
        check(catalog.conflicts()[0]=="Community.speedo"&&catalog.conflicts()[1]=="community.speedo",
            "stable conflict ordering");
    }
    fs::remove(themes/"community.speedo");
    check(write(themes/"Community.speedo",valid),"restore fixture");
    check(catalog.refresh(themes)==CatalogStatus::ok&&catalog.conflicts().empty(),"conflict cleared");
    Bridge bridge;
    const auto* entry=catalog.find("Community.speedo");
    if(entry)check(bridge.set_custom_theme(entry->theme),"activate without designer");
    const Bridge::Time t{};
    bridge.tick(t,[]{return Telemetry{20,true,true};});
    check(bridge.frame(t).count==2&&std::string_view(bridge.frame(t).commands[1].label.data())=="COMMUNITY","community theme displayed");
    check(catalog.refresh(root/"outside.speedo")==CatalogStatus::unsafe_root&&catalog.entries().size()==1,"failed refresh preserves catalog");
    check(catalog.rejected_count()==2,"failed scan preserves diagnostic snapshot");
    fs::remove(themes/"broken.speedo");fs::remove(themes/"large.speedo");
    fs::remove(themes/"Community.speedo");
    check(catalog.refresh(themes)==CatalogStatus::ok&&catalog.entries().empty(),"deleted theme absent");
    check(catalog.rejected_count()==0,"successful clean refresh clears diagnostics");
    check(std::string_view(bridge.frame(t).commands[1].label.data())=="COMMUNITY","active theme owned independently");
    bridge.clear_custom_theme();
    check(bridge.frame(t).count==2&&std::string_view(bridge.frame(t).commands[1].label.data())=="MPH","built-in restored");
    // Unrelated files are skipped before metadata lookup, but must still
    // count toward the scan budget. A failed scan retains the old snapshot.
    check(write(themes/"Community.speedo",valid),"restore known catalog entry");
    check(catalog.refresh(themes)==CatalogStatus::ok&&catalog.entries().size()==1,"baseline for budget");
    const auto crowded=root/"crowded";
    fs::create_directory(crowded);
    for(std::size_t i=0;i<=ThemeCatalog::max_scan;++i){
        std::ofstream file(crowded/(std::to_string(i)+".txt"));
        if(!file)return 2;
    }
    check(catalog.refresh(crowded)==CatalogStatus::budget_exceeded&&catalog.find("Community.speedo"),
        "ignored filenames still count against directory budget");
    return failures?1:0;
}
