#ifndef CROP_SERIALIZER_H
#define CROP_SERIALIZER_H

#include <nlohmann/json.hpp>

#include "crop_save_data.h"

class CropSerializer {
    static int read_integer(const nlohmann::json& value);

public:
    static nlohmann::json to_json(const CropSaveData& data);

    static CropSaveData from_json(const nlohmann::json& json);
};

#endif
