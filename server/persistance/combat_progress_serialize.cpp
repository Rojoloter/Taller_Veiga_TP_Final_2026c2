#include "combat_progress_serialize.h"

#include "../server_error.h"

int CombatProgressSerializer::read_integer(const nlohmann::json& value) {
    if (!value.is_number_integer()) {
        throw InvalidIndexError();
    }
    return value.get<int>();
}

std::map<int, std::set<int>> CombatProgressSerializer::read_defeated(const nlohmann::json& groups) {
    if (!groups.is_array()) {
        throw InvalidIndexError();
    }
    std::map<int, std::set<int>> defeated;
    for (const auto& group : groups) {
        if (!group.is_array() || group.size() != 2 || !group.at(1).is_array()) {
            throw InvalidIndexError();
        }
        const int group_id = read_integer(group.at(0));
        if (defeated.count(group_id)) {
            throw InvalidIndexError();
        }
        std::set<int> enemies;
        for (const auto& enemy : group.at(1)) {
            const int enemy_id = read_integer(enemy);
            if (!enemies.insert(enemy_id).second) {
                throw InvalidIndexError();
            }
        }
        defeated.emplace(group_id, enemies);
    }
    return defeated;
}

nlohmann::json CombatProgressSerializer::to_json(const CombatProgressSaveData& data) {
    return {
        {"last_skeleton_room", data.last_skeleton_room},
        {"consecutive_skeleton_rooms", data.consecutive_skeleton_rooms},
        {"defeated_vampires", data.defeated_vampires},
        {"defeated_orcs", data.defeated_orcs},
        {"skeletons_completed", data.skeletons_completed},
        {"vampires_completed", data.vampires_completed},
        {"orcs_completed", data.orcs_completed},
        {"skull_completed", data.skull_completed},
        {"room_has_skull", data.room_has_skull},
        {"received_enemy_damage", data.received_enemy_damage}
    };
}

CombatProgressSaveData CombatProgressSerializer::from_json(
    const nlohmann::json& json) {
    return CombatProgressSaveData{
        .last_skeleton_room = read_integer(json.at("last_skeleton_room")),
        .consecutive_skeleton_rooms = read_integer(json.at("consecutive_skeleton_rooms")),
        .defeated_vampires = read_defeated(json.at("defeated_vampires")),
        .defeated_orcs = read_defeated(json.at("defeated_orcs")),
        .skeletons_completed = json.at("skeletons_completed").get<bool>(),
        .vampires_completed = json.at("vampires_completed").get<bool>(),
        .orcs_completed = json.at("orcs_completed").get<bool>(),
        .skull_completed = json.at("skull_completed").get<bool>(),
        .room_has_skull = json.at("room_has_skull").get<bool>(),
        .received_enemy_damage = json.at("received_enemy_damage").get<bool>()
    };
}
