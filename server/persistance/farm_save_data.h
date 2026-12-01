#ifndef FARM_SAVE_DATA_H
#define FARM_SAVE_DATA_H

#include <cstdint>
#include <vector>

#include "../../common/messages/types.h"

#include "animal_save_data.h"
#include "cabin_save_data.h"
#include "chest_save_data.h"
#include "furniture_save_data.h"
#include "soil_save_data.h"

struct FarmSaveData {
    int max_cows;
    int max_chickens;
    int width;
    int height;

    std::vector<std::vector<SoilSaveData>> soil_blocks;
    std::vector<ChickenSaveData> chickens;
    std::vector<CowSaveData> cows;

    std::vector<Position> pasture;
    uint16_t next_animal_id;

    std::vector<ChestSaveData> chests;
    std::vector<DecorationSaveData> decorations;
    CabinSaveData cabin;
};

#endif
