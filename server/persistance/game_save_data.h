#ifndef GAME_SAVE_DATA_H
#define GAME_SAVE_DATA_H

#include <string>
#include <vector>

#include "../../common/map/map.h"
#include "../config/game_config.h"

#include "community_center_save_data.h"
#include "farm_save_data.h"
#include "player_save_date.h"

struct GameSaveData {
    std::string game_name;

    Map map;
    GameConfig config;

    int day;
    int next_mine_group_id;

    std::vector<PlayerSaveData> players;
    FarmSaveData farm;
    CommunityCenterSaveData community_center;
};

#endif
