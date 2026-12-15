#pragma once
#include "theme_io.hpp"
#include "theme_filename.hpp"
#include <filesystem>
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
        fs::directory_iterator it(root,ec),end;
        if(ec)return CatalogStatus::io_error;
        std::size_t scanned=0,rejected=0;
        while(it!=end){
            if(++scanned>max_scan)return CatalogStatus::budget_exceeded;
            const auto path=it->path();
            const auto st=it->symlink_status(ec);
            if(ec)return CatalogStatus::io_error;
            if(fs::is_regular_file(st)&&!fs::is_symlink(st)){
                const auto utf8=path.filename().u8string();
                const std::string filename(utf8.begin(),utf8.end());
                if(valid_theme_filename(filename)){
                    std::ifstream file(path,std::ios::binary);
                    CustomTheme theme;
                    if(file&&import_theme(file,theme)){
                        if(next.size()>=max_entries)return CatalogStatus::budget_exceeded;
                        next.push_back({filename,theme});
                    }else ++rejected;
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
        std::vector<std::string> conflicts;
        for(std::size_t i=0;i<next.size();){
            std::size_t j=i+1;
            const auto key=folded_theme_name(next[i].filename);
            while(j<next.size()&&folded_theme_name(next[j].filename)==key)++j;
            if(j==i+1)unique.push_back(std::move(next[i]));
            else for(auto k=i;k<j;++k)conflicts.push_back(next[k].filename);
            i=j;
        }
        entries_.swap(unique);conflicts_.swap(conflicts);rejected_=rejected;
        return conflicts_.empty()?CatalogStatus::ok:CatalogStatus::name_conflict;
    }
private:
    std::size_t rejected_=0;
    std::vector<CatalogEntry> entries_;
    std::vector<std::string> conflicts_;
};
} // namespace lards_speedo
