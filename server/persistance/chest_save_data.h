#ifndef CHEST_SAVE_DATA_H
#define CHEST_SAVE_DATA_H

#include <optional>
#include <vector>

#include "../game_logic/world_position.h"
#include "../game_logic/inventory/item_stack.h"

struct ChestSaveData {
    WorldPosition position;
    int width;
    int height;
    std::vector<std::optional<ItemStack>> inventory;
};

#endif
