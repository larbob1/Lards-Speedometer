#pragma once
#include "bridge.hpp"
#include "preferences.hpp"
#include "theme_catalog.hpp"
#include <chrono>
#include <array>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <istream>
#include <ostream>

namespace lards_speedo {
enum class SelectionResult { applied, builtin_fallback, invalid };
inline SelectionResult restore_selection(Bridge& bridge,const Preferences& p,const ThemeCatalog& catalog){
    if(!valid_preferences(p))return SelectionResult::invalid;
    const auto* entry=p.custom_filename.empty()?nullptr:catalog.find(p.custom_filename);
    if(!bridge.configure(p.display,entry?&entry->theme:nullptr))return SelectionResult::invalid;
    return !p.custom_filename.empty()&&!entry?SelectionResult::builtin_fallback:SelectionResult::applied;
}
// Control thread only. Failed explicit selection never changes preferences or bridge.
inline bool select_custom(Bridge& bridge,Preferences& p,const ThemeCatalog& catalog,std::string_view name){
    if(!valid_theme_filename(name))return false;
    const auto* entry=catalog.find(name);
    if(!entry)return false;
    auto candidate=p;
    candidate.custom_filename=entry->filename;
    if(!valid_preferences(candidate)||!bridge.configure(candidate.display,&entry->theme))return false;
    p=std::move(candidate);return true;
}
inline bool select_builtin(Bridge& bridge,Preferences& p,Theme theme){
    auto candidate=p;candidate.display.theme=theme;candidate.custom_filename.clear();
    if(!valid_preferences(candidate)||!bridge.configure(candidate.display,nullptr))return false;
    p=std::move(candidate);return true;
}
inline bool read_preferences(std::istream& stream,Preferences& out){
    try{
        std::array<char,4097> bytes{};
        stream.read(bytes.data(),static_cast<std::streamsize>(bytes.size()));
        const auto n=stream.gcount();
        if(stream.bad()||!stream.eof()||n<0||n>4096)return false;
        return parse_preferences(std::string_view(bytes.data(),static_cast<std::size_t>(n)),out);
    }catch(const std::ios_base::failure&){return false;}
}
enum class ConfigResult {ok,missing,invalid,io_error};
// Root must be an existing, trusted mod-owned folder. No writes to the game or
// saves; only speedo.conf. Do not call these functions during rendering.
inline ConfigResult load_runtime_preferences(const std::filesystem::path& root,Preferences& out){
    namespace fs=std::filesystem;
    std::error_code ec;
    const auto rs=fs::symlink_status(root,ec);
    if(ec||!fs::is_directory(rs)||fs::is_symlink(rs))return ConfigResult::io_error;
    const auto path=root/"speedo.conf";
    const auto st=fs::symlink_status(path,ec);
    if(st.type()==fs::file_type::not_found&&(!ec||ec==std::errc::no_such_file_or_directory))
        return ConfigResult::missing;
    if(ec||!fs::is_regular_file(st)||fs::is_symlink(st))return ConfigResult::io_error;
    std::ifstream in(path,std::ios::binary);
    if(!in)return ConfigResult::io_error;
    return read_preferences(in,out)?ConfigResult::ok:ConfigResult::invalid;
}
inline bool save_runtime_preferences(const std::filesystem::path& root,const Preferences& p){
    namespace fs=std::filesystem;
    const auto data=serialize_preferences(p);
    if(data.empty())return false;
    std::error_code ec;
    const auto rs=fs::symlink_status(root,ec);
    if(ec||!fs::is_directory(rs)||fs::is_symlink(rs))return false;
    const auto path=root/"speedo.conf";
    const auto st=fs::symlink_status(path,ec);
    const bool missing=st.type()==fs::file_type::not_found&&(!ec||ec==std::errc::no_such_file_or_directory);
    if(!missing&&(ec||!fs::is_regular_file(st)||fs::is_symlink(st)))return false;
    ec.clear();
    const auto stamp=std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    fs::path temporary;
    for(unsigned i=0;i<16;++i){
        auto candidate=root/(".speedo-save-"+stamp+"-"+std::to_string(i));
        if(fs::create_directory(candidate,ec)){temporary=std::move(candidate);break;}
        if(ec&&ec!=std::errc::file_exists)return false;
        ec.clear();
    }
    if(temporary.empty())return false;
    struct Cleanup{fs::path path;~Cleanup(){std::error_code e;fs::remove(path/"config",e);fs::remove(path,e);}} cleanup{temporary};
    const auto staged=temporary/"config";
    {
        std::ofstream out(staged,std::ios::binary|std::ios::trunc);
        if(!out)return false;
        out.write(data.data(),static_cast<std::streamsize>(data.size()));
        out.flush();
        if(!out)return false;
        out.close();
        if(!out)return false;
    }
    // Same-filesystem rename; never delete the existing configuration as a fallback.
    // Atomic visibility is intended; no guarantee of durability after power loss.
    fs::rename(staged,path,ec);
    return !ec;
}
} // namespace lards_speedo
