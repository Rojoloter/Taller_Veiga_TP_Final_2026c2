#ifndef GAME_SERIALIZER_H
#define GAME_SERIALIZER_H

#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <vector>

#include <nlohmann/json.hpp>

#include "../../common/messages/types.h"

#include "animal_save_data.h"
#include "cabin_save_data.h"
#include "chest_save_data.h"
#include "combat_progress_save_data.h"
#include "community_center_save_data.h"
#include "crop_save_data.h"
#include "donation_set_save_data.h"
#include "farm_save_data.h"
#include "furniture_save_data.h"
#include "game_save_data.h"
#include "match_save_data.h"
#include "player_save_date.h"
#include "soil_save_data.h"

// Convierte los estados guardados a JSON y viceversa
class GameSerializer {
    static nlohmann::json config_to_json(const GameConfig& config);
    static GameConfig config_from_json(const nlohmann::json& json);

    static nlohmann::json enemy_stats_to_json(const EnemyStats& stats);
    static EnemyStats enemy_stats_from_json(const nlohmann::json& json);

    static nlohmann::json player_stats_to_json(const PlayerStats& stats);
    static PlayerStats player_stats_from_json(const nlohmann::json& json);

    static int read_integer(const nlohmann::json& value);
    static int read_combat_integer(const nlohmann::json& value);
    static int read_crop_integer(const nlohmann::json& value);
    static uint16_t read_animal_id(const nlohmann::json& value);
    static Position read_tile_position(const nlohmann::json& json);
    static PlayerId read_player_id(const nlohmann::json& value);
    static std::map<int, std::set<int>> read_defeated(const nlohmann::json& groups);

public:
    static nlohmann::json match_to_json(const MatchSaveData& data);
    static MatchSaveData match_from_json(const nlohmann::json& json);

    static nlohmann::json game_to_json(const GameSaveData& data);
    static GameSaveData game_from_json(const nlohmann::json& json);

    static nlohmann::json inventory_to_json(const std::vector<std::optional<ItemStack>>& slots);
    static std::vector<std::optional<ItemStack>> inventory_from_json(const nlohmann::json& json);

    static nlohmann::json player_to_json(const PlayerSaveData& data);
    static PlayerSaveData player_from_json(const nlohmann::json& json);

    static nlohmann::json donation_set_to_json(const DonationSetSaveData& data);
    static DonationSetSaveData donation_set_from_json(const nlohmann::json& json);

    static nlohmann::json combat_progress_to_json(const CombatProgressSaveData& data);
    static CombatProgressSaveData combat_progress_from_json(const nlohmann::json& json);

    static nlohmann::json community_center_to_json(const CommunityCenterSaveData& data);
    static CommunityCenterSaveData community_center_from_json(const nlohmann::json& json);

    static nlohmann::json chicken_to_json(const ChickenSaveData& data);
    static ChickenSaveData chicken_from_json(const nlohmann::json& json);
    static nlohmann::json cow_to_json(const CowSaveData& data);
    static CowSaveData cow_from_json(const nlohmann::json& json);

    static nlohmann::json crop_to_json(const CropSaveData& data);
    static CropSaveData crop_from_json(const nlohmann::json& json);

    static nlohmann::json soil_to_json(const SoilSaveData& data);
    static SoilSaveData soil_from_json(const nlohmann::json& json);

    static nlohmann::json chest_to_json(const ChestSaveData& data);
    static ChestSaveData chest_from_json(const nlohmann::json& json);

    static nlohmann::json bed_to_json(const BedSaveData& data);
    static BedSaveData bed_from_json(const nlohmann::json& json);

    static nlohmann::json decoration_to_json(const DecorationSaveData& data);
    static DecorationSaveData decoration_from_json(const nlohmann::json& json);

    static nlohmann::json cabin_to_json(const CabinSaveData& data);
    static CabinSaveData cabin_from_json(const nlohmann::json& json);

    static nlohmann::json farm_to_json(const FarmSaveData& data);
    static FarmSaveData farm_from_json(const nlohmann::json& json);
};

#endif
