#ifndef ANIMAL_SERIALIZER_H
#define ANIMAL_SERIALIZER_H

#include <nlohmann/json.hpp>

#include "animal_save_data.h"

class AnimalSerializer {
    static int read_integer(const nlohmann::json& value);

    static uint16_t read_id(const nlohmann::json& value);

    static Position read_position(const nlohmann::json& json);
public:
    static nlohmann::json chicken_to_json(const ChickenSaveData& data);

    static nlohmann::json cow_to_json(const CowSaveData& data);

    static ChickenSaveData chicken_from_json(const nlohmann::json& json);

    static CowSaveData cow_from_json(const nlohmann::json& json);
};

#endif