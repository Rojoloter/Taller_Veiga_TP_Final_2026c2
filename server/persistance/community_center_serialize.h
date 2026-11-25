#ifndef COMMUNITY_CENTER_SERIALIZER_H
#define COMMUNITY_CENTER_SERIALIZER_H

#include <nlohmann/json.hpp>

#include "community_center_save_data.h"

class CommunityCenterSerializer {

    static int read_integer(const nlohmann::json& value);

    static PlayerId read_player_id(const nlohmann::json& value);
public:
    static nlohmann::json to_json(const CommunityCenterSaveData& data);

    static CommunityCenterSaveData from_json(const nlohmann::json& json);
};

#endif