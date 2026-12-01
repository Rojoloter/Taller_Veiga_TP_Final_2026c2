#ifndef CROP_SAVE_DATA_H
#define CROP_SAVE_DATA_H

#include "../../common/game/crop_type.h"

struct CropSaveData {
    CropType type;
    int crop_growth_days;
    int water_per_day;
    int base_gold_price;

    int crop_age;
    int time_from_last_water;
    int accumulated_watering_delay;

    int regrow_days = 0;
};

#endif
