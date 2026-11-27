#ifndef SOIL_SERIALIZER_H
#define SOIL_SERIALIZER_H

#include <nlohmann/json.hpp>

#include "soil_save_data.h"

class SoilSerializer {
public:
    static nlohmann::json to_json(const SoilSaveData& data);

    static SoilSaveData from_json(const nlohmann::json& json);
};

#endif
