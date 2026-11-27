#ifndef SOIL_SAVE_DATA_H
#define SOIL_SAVE_DATA_H

#include <optional>

#include "crop_save_data.h"

struct SoilSaveData {
    bool is_treated;
    std::optional<CropSaveData> planted_crop;
};

#endif
