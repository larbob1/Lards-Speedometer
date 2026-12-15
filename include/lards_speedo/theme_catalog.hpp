#pragma once
#include "theme_io.hpp"
#include "theme_filename.hpp"
#include <filesystem>
#include <algorithm>
#include <string_view>
#include <fstream>
#include <vector>
#include <string>

namespace lards_speedo {
// Portable filename IDs, not paths. A catalog is rooted at a trusted,
// mod-owned directory supplied by the host. No recursive scans.
inline std::string folded_theme_name(std::string name){
    for(auto& c:name)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
    return name;
}
// Allocation-free comparison of portable ASCII filenames.
inline bool theme_name_less(std::string_view a,std::string_view b) noexcept {
    const auto lower=[](char c){return c>='A'&&c<='Z'?char(c-'A'+'a'):c;};
    return std::lexicographical_compare(a.begin(),a.end(),b.begin(),b.end(),
        [&](char x,char y){return lower(x)<lower(y);});
}
struct CatalogEntry {std::string filename;CustomTheme theme;};
enum class CatalogStatus {ok, missing, unsafe_root, io_error, budget_exceeded, name_conflict};
class ThemeCatalog {
public:
    static constexpr std::size_t max_entries=128;
    static constexpr std::size_t max_scan=1024;
    std::size_t rejected_count() const noexcept{return rejected_;}
    const std::vector<CatalogEntry>& entries() const noexcept{return entries_;}
    const std::vector<std::string>& conflicts() const noexcept{return conflicts_;}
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
            entries_.clear();conflicts_.clear();rejected_=0;return CatalogStatus::missing;
        }
        if(ec)return CatalogStatus::io_error;
        if(!fs::is_directory(status)||fs::is_symlink(status))return CatalogStatus::unsafe_root;
        std::vector<CatalogEntry> next;
        std::vector<std::string> names; // bounded by max_scan, including malformed files
        fs::directory_iterator it(root,ec),end;
        if(ec)return CatalogStatus::io_error;
        std::size_t scanned=0,rejected=0;
        while(it!=end){
            if(++scanned>max_scan)return CatalogStatus::budget_exceeded;
            const auto& path=it->path();
            // Reject unrelated names before asking the filesystem for their
            // metadata. Every directory entry still counts toward max_scan.
            if(path.extension()==".speedo"){
                const auto utf8=path.filename().u8string();
                const std::string filename(utf8.begin(),utf8.end());
                if(valid_theme_filename(filename)){
                    const auto st=it->symlink_status(ec);
                    if(ec)return CatalogStatus::io_error;
                    if(fs::is_regular_file(st)&&!fs::is_symlink(st)){
                        names.push_back(filename);
                        std::ifstream file(path,std::ios::binary);
                        CustomTheme theme;
                        if(file&&import_theme(file,theme)){
                            if(next.size()>=max_entries)return CatalogStatus::budget_exceeded;
                            next.push_back({filename,theme});
                        }else ++rejected;
                    }
                }
            }
            it.increment(ec);
            if(ec)return CatalogStatus::io_error;
        }
        // Detect collisions even if one of the competing files is malformed.
        // Otherwise copying the folder to a case-insensitive filesystem could
        // silently replace the accepted theme with the rejected one.
        std::sort(names.begin(),names.end(),[](const auto& a,const auto& b){
            if(theme_name_less(a,b))return true;
            if(theme_name_less(b,a))return false;
            return a<b; // deterministic spelling order within a collision
        });
        std::vector<std::string> conflicts;
        for(std::size_t i=0;i<names.size();){
            std::size_t j=i+1;
            while(j<names.size()&&!theme_name_less(names[i],names[j]))++j;
            if(j-i>1)for(auto k=i;k<j;++k)conflicts.push_back(std::move(names[k]));
            i=j;
        }
        next.erase(std::remove_if(next.begin(),next.end(),[&](const auto& entry){
            return std::binary_search(conflicts.begin(),conflicts.end(),entry.filename,theme_name_less);
        }),next.end());
        std::sort(next.begin(),next.end(),[](const auto& a,const auto& b){
            return theme_name_less(a.filename,b.filename);
        });
        entries_.swap(next);conflicts_.swap(conflicts);rejected_=rejected;
        return conflicts_.empty()?CatalogStatus::ok:CatalogStatus::name_conflict;
    }
private:
    std::size_t rejected_=0;
    std::vector<CatalogEntry> entries_;
    std::vector<std::string> conflicts_;
};
} // namespace lards_speedo
