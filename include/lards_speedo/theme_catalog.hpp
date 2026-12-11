#pragma once
#include "theme_io.hpp"
#include <filesystem>
#include <fstream>
#include <vector>
#include <string>

namespace lards_speedo {
// Portable filename IDs, not paths. A catalog is rooted at a trusted,
// mod-owned directory supplied by the host. No recursive scans.
inline bool valid_theme_filename(std::string_view name) noexcept {
    constexpr std::string_view suffix=".speedo";
    if(name.size()<=suffix.size()||name.size()>71||
        name.substr(name.size()-suffix.size())!=suffix)return false;
    const auto stem=name.substr(0,name.size()-suffix.size());
    for(char c:stem)
        if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return false;
    std::string_view reserved[]={"CON","PRN","AUX","NUL","COM1","COM2","COM3","COM4","COM5","COM6","COM7","COM8","COM9",
        "LPT1","LPT2","LPT3","LPT4","LPT5","LPT6","LPT7","LPT8","LPT9"};
    for(auto r:reserved){
        if(stem.size()!=r.size())continue;
        bool equal=true;
        for(std::size_t i=0;i<r.size();++i){
            char c=stem[i];if(c>='a'&&c<='z')c=char(c-'a'+'A');
            if(c!=r[i]){equal=false;break;}
        }
        if(equal)return false;
    }
    return true;
}
inline std::string folded_theme_name(std::string name){
    for(auto& c:name)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
    return name;
}
struct CatalogEntry {std::string filename;CustomTheme theme;};
enum class CatalogStatus {ok, missing, unsafe_root, io_error, budget_exceeded};
class ThemeCatalog {
public:
    static constexpr std::size_t max_entries=128;
    static constexpr std::size_t max_scan=1024;
    const std::vector<CatalogEntry>& entries() const noexcept{return entries_;}
    const CatalogEntry* find(std::string_view filename) const noexcept {
        for(const auto& entry:entries_)if(entry.filename==filename)return &entry;
        return nullptr;
    }
    // Explicit control-thread refresh. Failure retains the prior catalog.
    // This is intended for a user-owned directory, not an attacker-writable
    // shared filesystem. Symlink checks do not provide race-proof file opens.
    CatalogStatus refresh(const std::filesystem::path& root){
        namespace fs=std::filesystem;
        std::error_code ec;
        auto status=fs::symlink_status(root,ec);
        if(status.type()==fs::file_type::not_found&&
            (!ec||ec==std::errc::no_such_file_or_directory)){
            entries_.clear();return CatalogStatus::missing;
        }
        if(ec)return CatalogStatus::io_error;
        if(!fs::is_directory(status)||fs::is_symlink(status))return CatalogStatus::unsafe_root;
        std::vector<CatalogEntry> next;
        fs::directory_iterator it(root,ec),end;
        if(ec)return CatalogStatus::io_error;
        std::size_t scanned=0;
        while(it!=end){
            if(++scanned>max_scan)return CatalogStatus::budget_exceeded;
            const auto path=it->path();
            const auto st=it->symlink_status(ec);
            if(ec)return CatalogStatus::io_error;
            if(fs::is_regular_file(st)&&!fs::is_symlink(st)){
                const auto filename=path.filename().u8string();
                if(valid_theme_filename(filename)){
                    std::ifstream file(path,std::ios::binary);
                    CustomTheme theme;
                    if(file&&import_theme(file,theme)){
                        if(next.size()>=max_entries)return CatalogStatus::budget_exceeded;
                        next.push_back({filename,theme});
                    }
                }
            }
            it.increment(ec);
            if(ec)return CatalogStatus::io_error;
        }
        // Reject case-insensitive collisions consistently on Windows and Linux.
        std::sort(next.begin(),next.end(),[](const auto& a,const auto& b){
            return folded_theme_name(a.filename)<folded_theme_name(b.filename);
        });
        std::vector<CatalogEntry> unique;
        for(std::size_t i=0;i<next.size();){
            std::size_t j=i+1;
            const auto key=folded_theme_name(next[i].filename);
            while(j<next.size()&&folded_theme_name(next[j].filename)==key)++j;
            if(j==i+1)unique.push_back(std::move(next[i]));
            i=j;
        }
        entries_.swap(unique);return CatalogStatus::ok;
    }
private:
    std::vector<CatalogEntry> entries_;
};
} // namespace lards_speedo
