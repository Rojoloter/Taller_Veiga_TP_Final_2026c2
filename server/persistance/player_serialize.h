#ifndef PLAYER_SERIALIZER_H
#define PLAYER_SERIALIZER_H

#include <nlohmann/json.hpp>

#include "player_save_date.h"

class PlayerSerializer {

    static std::vector<std::optional<ItemStack>> inventory_from_json(const nlohmann::json& inventory);
public:
    static nlohmann::json to_json(const PlayerSaveData& data);

    static PlayerSaveData from_json(const nlohmann::json& json);
};

#endif