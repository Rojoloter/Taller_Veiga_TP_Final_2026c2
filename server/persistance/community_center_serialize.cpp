#include "community_center_serialize.h"
#include <cstdint>
#include "combat_progress_serialize.h"
#include "donation_set_serialize.h"
#include "server/server_error.h"

int CommunityCenterSerializer::read_integer(const nlohmann::json& value) {
    if (!value.is_number_integer()) {
        throw InvalidItemError();
    }
    return value.get<int>();
}

PlayerId CommunityCenterSerializer::read_player_id(const nlohmann::json& value) {
    const int id = read_integer(value);
    if (id < 0 || id > UINT8_MAX) {
        throw InvalidIndexError();
    }
    return static_cast<PlayerId>(id);
}

nlohmann::json CommunityCenterSerializer::to_json(
    const CommunityCenterSaveData& data) {
    nlohmann::json combat_progress = nlohmann::json::array();
    for (const auto& entry : data.combat_progress) {
        combat_progress.push_back({
            {"player_id", entry.first},
            {"progress", CombatProgressSerializer::to_json(entry.second)}
        });
    }
    nlohmann::json rewarded_players = nlohmann::json::array();
    for (const auto& entry : data.rewarded_players) {
        rewarded_players.push_back({
            {"set_type", static_cast<int>(entry.first)},
            {"players", entry.second}
        });
    }
    return {
        {"crops", DonationSetSerializer::to_json(data.crops)},
        {"minerals", DonationSetSerializer::to_json(data.minerals)},
        {"animal_products", DonationSetSerializer::to_json(data.animal_products)},
        {"donated_gold", data.donated_gold},
        {"money_completion_day", data.money_completion_day},
        {"combat_progress", combat_progress},
        {"rewarded_players", rewarded_players}
    };
}

CommunityCenterSaveData CommunityCenterSerializer::from_json(const nlohmann::json& json) {
    CommunityCenterSaveData data{
        .crops = DonationSetSerializer::from_json(json.at("crops")),
        .minerals = DonationSetSerializer::from_json(json.at("minerals")),
        .animal_products = DonationSetSerializer::from_json(json.at("animal_products")),
        .donated_gold = read_integer(json.at("donated_gold")),
        .money_completion_day = read_integer(json.at("money_completion_day")),
        .combat_progress = {},
        .rewarded_players = {}
    };
    const auto& combat_progress = json.at("combat_progress");
    if (!combat_progress.is_array()) {
        throw InvalidItemError();
    }
    for (const auto& entry : combat_progress) {
        const PlayerId id = read_player_id(entry.at("player_id"));
        if (data.combat_progress.count(id)) {
            throw InvalidIndexError();
        }
        data.combat_progress.emplace(id,CombatProgressSerializer::from_json(entry.at("progress")));
    }
    const auto& rewarded_players = json.at("rewarded_players");
    if (!rewarded_players.is_array()) {
        throw InvalidItemError();
    }
    for (const auto& entry : rewarded_players) {
        const int type = read_integer(entry.at("set_type"));
        if (type < static_cast<int>(CommunitySetType::CROPS) || type > static_cast<int>(CommunitySetType::MONEY)) {
            throw InvalidCommunitySetError();
        }
        const auto set_type = static_cast<CommunitySetType>(type);
        if (data.rewarded_players.count(set_type)) {
            throw InvalidCommunitySetError();
        }
        const auto& players = entry.at("players");
        if (!players.is_array()) {
            throw InvalidItemError();
        }
        std::set<PlayerId> recipients;
        for (const auto& player : players) {
            const PlayerId id = read_player_id(player);
            if (!recipients.insert(id).second) {
                throw InvalidIndexError();
            }
        }
        data.rewarded_players.emplace(set_type, recipients);
    }
    return data;
}
