#pragma once
#include "theme_export.hpp"
#include <istream>
#include <ostream>

namespace lards_speedo {
// The caller owns file selection and path policy. No filesystem access,
// directory traversal or background I/O takes place in these helpers.
inline bool import_theme(std::istream& stream, CustomTheme& theme) {
    try {
        std::array<char,8193> bytes{};
        stream.read(bytes.data(),static_cast<std::streamsize>(bytes.size()));
        const auto length=stream.gcount();
        if(stream.bad()||!stream.eof()||length<0||length>8192)return false;
        return parse_custom_theme(std::string_view(bytes.data(),static_cast<std::size_t>(length)),theme);
    } catch(const std::ios_base::failure&) {return false;}
}
inline bool write_theme(std::ostream& stream,const CustomTheme& theme) {
    const auto content=export_custom_theme(theme);
    if(content.empty())return false;
    try {
        stream.write(content.data(),static_cast<std::streamsize>(content.size()));
        stream.flush();
        return static_cast<bool>(stream);
    } catch(const std::ios_base::failure&) {return false;}
}
} // namespace lards_speedo
