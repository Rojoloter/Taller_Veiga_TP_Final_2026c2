#ifndef MATCH_SAVE_DATA_H
#define MATCH_SAVE_DATA_H

#include <map>
#include <string>

#include "../../common/message.h"
#include "game_save_data.h"

struct MatchSaveData {
    std::string code;
    GameSaveData game;

    std::map<std::string, PlayerId> player_ids;
};

#endif
