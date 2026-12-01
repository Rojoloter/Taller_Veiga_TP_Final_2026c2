#ifndef CABIN_SAVE_DATA_H
#define CABIN_SAVE_DATA_H

#include <vector>

#include "../../common/map/map.h"

#include "chest_save_data.h"
#include "furniture_save_data.h"

struct CabinSaveData {
    int width;
    int height;

    std::vector<BedSaveData> beds;
    std::vector<ChestSaveData> chests;
    std::vector<DecorationSaveData> decorations;
};

#endif
