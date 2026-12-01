#ifndef PLAYER_SAVE_DATA_H
#define PLAYER_SAVE_DATA_H

#include <optional>
#include <vector>

#include "../../common/map/map.h"
#include "../../common/messages/types.h"
#include "../game_logic/inventory/item_stack.h"
#include "../game_logic/player_stats.h"
#include "../game_logic/world_position.h"

struct PlayerSaveData {
    PlayerId id;
    PlayerStats stats;
    WorldPosition position;
    ZoneId zone;

    int health;
    int energy;
    int gold_coins;

    std::vector<std::optional<ItemStack>> inventory;
};

#endif
