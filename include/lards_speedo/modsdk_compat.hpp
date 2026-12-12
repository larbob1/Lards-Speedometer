#pragma once
#include <modsdk/modsdk.h>
#include <algorithm>
#include <cstddef>
#include <cstring>

namespace lards_speedo {
// Keep the tested host/build allowlist in one place. A match is necessary
// but not sufficient for successful loading or gameplay compatibility.
enum class GameCompatibility {
    supported, missing_game, incomplete_game, missing_host, missing_build,
    unsupported_host, unsupported_build
};

inline GameCompatibility classify_modsdk_game(const modsdk_game* game) noexcept {
    constexpr auto required=std::max({
        offsetof(modsdk_game,host)+sizeof(game->host),
        offsetof(modsdk_game,build)+sizeof(game->build)});
    if(!game)return GameCompatibility::missing_game;
    if(game->size<required)return GameCompatibility::incomplete_game;
    if(!game->host||!*game->host)return GameCompatibility::missing_host;
    if(!game->build||!*game->build)return GameCompatibility::missing_build;
    if(std::strcmp(game->host,"larp")!=0&&std::strcmp(game->host,"darner")!=0)
        return GameCompatibility::unsupported_host;
    if(std::strcmp(game->build,"1794606036")!=0)return GameCompatibility::unsupported_build;
    return GameCompatibility::supported;
}
inline bool supported_modsdk_game(const modsdk_game* game) noexcept {
    return classify_modsdk_game(game)==GameCompatibility::supported;
}
// Fixed messages avoid logging untrusted host strings or personal paths.
inline const char* modsdk_game_rejection(GameCompatibility result) noexcept {
    switch(result){
    case GameCompatibility::supported:return nullptr;
    case GameCompatibility::missing_game:return "Speedometer load refused: host returned no game information";
    case GameCompatibility::incomplete_game:return "Speedometer load refused: incomplete game information structure";
    case GameCompatibility::missing_host:return "Speedometer load refused: host identity missing";
    case GameCompatibility::missing_build:return "Speedometer load refused: game build identity missing";
    case GameCompatibility::unsupported_host:return "Speedometer load refused: host not on compatibility allowlist";
    case GameCompatibility::unsupported_build:return "Speedometer load refused: game build not on compatibility allowlist (expected 1794606036)";
    }
    return "Speedometer load refused: unknown compatibility result";
}
}
