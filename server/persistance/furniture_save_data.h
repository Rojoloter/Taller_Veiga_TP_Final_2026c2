#ifndef FURNITURE_SAVE_DATA_H
#define FURNITURE_SAVE_DATA_H

#include "../../common/messages/types.h"
#include "../game_logic/world_position.h"

struct BedSaveData {
    PlayerId owner_id;
    WorldPosition position;
    int width;
    int height;
};

struct DecorationSaveData {
    ItemType type;
    WorldPosition position;
    int width;
    int height;
};

#endif
