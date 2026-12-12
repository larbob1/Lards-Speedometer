#pragma once
#include <string_view>

namespace lards_speedo {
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
} // namespace lards_speedo
