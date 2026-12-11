#pragma once
#include <modsdk/modsdk.h>
#include <algorithm>
#include <cstddef>
#include <cstring>

namespace lards_speedo {
// Keep the tested host/build allowlist in one place. A match is necessary
// but not sufficient for successful loading or gameplay compatibility.
inline bool supported_modsdk_game(const modsdk_game* game) noexcept {
    constexpr auto required=std::max({
        offsetof(modsdk_game,host)+sizeof(game->host),
        offsetof(modsdk_game,build)+sizeof(game->build)});
    return game&&game->size>=required&&game->host&&game->build&&
        std::strcmp(game->build,"1794606036")==0&&
        (std::strcmp(game->host,"larp")==0||std::strcmp(game->host,"darner")==0);
}
}
