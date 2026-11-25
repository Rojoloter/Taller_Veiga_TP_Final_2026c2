#ifndef COMBAT_PROGRESS_SERIALIZER_H
#define COMBAT_PROGRESS_SERIALIZER_H

#include <nlohmann/json.hpp>

#include "combat_progress_save_data.h"

class CombatProgressSerializer {
    static int read_integer(const nlohmann::json& value);

    static std::map<int, std::set<int>> read_defeated(const nlohmann::json& groups);

public:
    static nlohmann::json to_json(const CombatProgressSaveData& data);

    static CombatProgressSaveData from_json(const nlohmann::json& json);
};

#endif
