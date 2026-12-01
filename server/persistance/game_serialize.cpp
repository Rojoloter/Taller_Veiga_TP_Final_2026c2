#include "game_serialize.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <limits>
#include <string>

#include "../../common/game/crop_type.h"
#include "../../common/map/map.h"
#include "../../common/map/map_file.h"
#include "../server_error.h"

nlohmann::json GameSerializer::match_to_json(const MatchSaveData& data) {
    nlohmann::json characters = nlohmann::json::array();

    for (const auto& pair: data.player_ids) {
        const auto hairstyle = data.hairstyles.find(pair.first);
        characters.push_back(
                {{"name", pair.first},
                 {"id", pair.second},
                 {"hairstyle", hairstyle == data.hairstyles.end() ? 0 : hairstyle->second}});
    }

    return {{"code", data.code},
            {"game", game_to_json(data.game)},
            {"characters", characters},
            {"multiplayer", data.multiplayer}};
}

MatchSaveData GameSerializer::match_from_json(const nlohmann::json& json) {
    const auto& characters = json.at("characters");
    if (!characters.is_array()) {
        throw InvalidItemError();
    }

    MatchSaveData data{.code = json.at("code").get<std::string>(),
                       .game = game_from_json(json.at("game")),
                       .player_ids = {},
                       .hairstyles = {},
                       .multiplayer = json.value("multiplayer", characters.size() > 1)};

    std::set<PlayerId> used_ids;

    for (const auto& character: characters) {
        const std::string name = character.at("name").get<std::string>();
        const PlayerId id = read_player_id(character.at("id"));
        // Los guardados de antes no tenían el peinado: el primero.
        data.hairstyles[name] = character.value("hairstyle", HairstyleId{0});
        const auto name_result = data.player_ids.emplace(name, id);
        const auto id_result = used_ids.insert(id);

        if (!name_result.second || !id_result.second) {
            throw InvalidItemError();
        }
    }

    return data;
}

nlohmann::json GameSerializer::game_to_json(const GameSaveData& data) {
    nlohmann::json players = nlohmann::json::array();

    std::transform(data.players.begin(), data.players.end(), std::back_inserter(players),
                   [](const auto& player) { return nlohmann::json(player_to_json(player)); });

    return {{"game_name", data.game_name},
            {"map", nlohmann::json::parse(map_to_json(data.map))},
            {"config", config_to_json(data.config)},
            {"day", data.day},
            {"next_mine_group_id", data.next_mine_group_id},
            {"players", players},
            {"farm", farm_to_json(data.farm)},
            {"community_center", community_center_to_json(data.community_center)}};
}

GameSaveData GameSerializer::game_from_json(const nlohmann::json& json) {
    const auto& players = json.at("players");
    if (!players.is_array()) {
        throw InvalidItemError();
    }

    GameSaveData data{.game_name = json.at("game_name").get<std::string>(),
                      .map = json_to_map(json.at("map").dump()),
                      .config = config_from_json(json.at("config")),
                      .day = read_integer(json.at("day")),
                      .next_mine_group_id = read_integer(json.at("next_mine_group_id")),
                      .players = {},
                      .farm = farm_from_json(json.at("farm")),
                      .community_center = community_center_from_json(json.at("community_center"))};

    for (const auto& player: players) {
        data.players.push_back(player_from_json(player));
    }

    return data;
}

nlohmann::json GameSerializer::config_to_json(const GameConfig& config) {
    nlohmann::json crops = nlohmann::json::array();

    for (const auto& pair: config.crops) {
        const CropRules& rules = pair.second;

        crops.push_back({{"type", static_cast<int>(pair.first)},
                         {"growth_days", rules.growth_days},
                         {"water_per_day", rules.water_per_day},
                         {"base_gold_price", rules.base_gold_price},
                         {"regrow_days", rules.regrow_days}});
    }

    return {{"max_players", config.max_players},
            {"max_initial_gold", config.max_initial_gold},
            {"ms_per_minute", config.ms_per_minute},
            {"player", player_stats_to_json(config.player)},
            {"energy",
             {{"till", config.energy.till},
              {"water", config.energy.water},
              {"plant", config.energy.plant},
              {"harvest", config.energy.harvest},
              {"collect_from_animal", config.energy.collect_from_animal},
              {"place_furniture", config.energy.place_furniture},
              {"talk_to_merchant", config.energy.talk_to_merchant},
              {"attack", config.energy.attack},
              {"mine", config.energy.mine}}},
            {"seed_prices", config.seed_prices},
            {"crop_prices", config.crop_prices},
            {"animal_product_prices", config.animal_product_prices},
            {"mineral_prices", config.mineral_prices},
            {"furniture_prices", config.furniture_prices},
            {"cow_prices", {{"buy", config.cow_prices.buy}, {"sell", config.cow_prices.sell}}},
            {"chicken_prices",
             {{"buy", config.chicken_prices.buy}, {"sell", config.chicken_prices.sell}}},
            {"quality_multipliers", config.quality_multipliers},
            {"crops", crops},
            {"max_cows", config.max_cows},
            {"max_chickens", config.max_chickens},
            {"robin_products_per_day", config.robin_products_per_day},
            {"max_gold_dropped", config.max_gold_dropped},
            {"skeleton", enemy_stats_to_json(config.skeleton)},
            {"skeleton_resurrection_ms", config.skeleton_resurrection_ms},
            {"orc", enemy_stats_to_json(config.orc)},
            {"vampire", enemy_stats_to_json(config.vampire)},
            {"skull", enemy_stats_to_json(config.skull)},
            {"skull_flame_speed", config.skull_flame_speed},
            {"spikes",
             {{"inactive_ms", config.spikes.inactive_ms},
              {"active_ms", config.spikes.active_ms},
              {"damage", config.spikes.damage}}},
            {"flamethrower",
             {{"inactive_ms", config.flamethrower.inactive_ms},
              {"active_ms", config.flamethrower.active_ms},
              {"flame_speed", config.flamethrower.flame_speed},
              {"damage", config.flamethrower.damage},
              {"shot_interval_ms", config.flamethrower.shot_interval_ms}}}};
}

GameConfig GameSerializer::config_from_json(const nlohmann::json& json) {
    GameConfig config;

    const int max_players = read_integer(json.at("max_players"));
    if (max_players < 0 || max_players > UINT8_MAX) {
        throw InvalidQuantityError();
    }
    config.max_players = static_cast<uint8_t>(max_players);
    config.max_initial_gold = read_integer(json.at("max_initial_gold"));

    if (!json.at("ms_per_minute").is_number_integer()) {
        throw InvalidTimeError();
    }
    config.ms_per_minute = json.at("ms_per_minute").get<int64_t>();

    config.player = player_stats_from_json(json.at("player"));

    const auto& energy = json.at("energy");
    config.energy =
            EnergyCosts{.till = read_integer(energy.at("till")),
                        .water = read_integer(energy.at("water")),
                        .plant = read_integer(energy.at("plant")),
                        .harvest = read_integer(energy.at("harvest")),
                        .collect_from_animal = read_integer(energy.at("collect_from_animal")),
                        .place_furniture = read_integer(energy.at("place_furniture")),
                        .talk_to_merchant = read_integer(energy.at("talk_to_merchant")),
                        .attack = read_integer(energy.at("attack")),
                        .mine = read_integer(energy.at("mine"))};

    config.seed_prices = json.at("seed_prices").get<std::map<ItemType, int>>();
    config.crop_prices = json.at("crop_prices").get<std::map<ItemType, int>>();
    config.animal_product_prices = json.at("animal_product_prices").get<std::map<ItemType, int>>();
    config.mineral_prices = json.at("mineral_prices").get<std::map<ItemType, int>>();
    config.furniture_prices = json.at("furniture_prices").get<std::map<ItemType, int>>();

    const auto& cow_prices = json.at("cow_prices");
    config.cow_prices = AnimalPrices{.buy = read_integer(cow_prices.at("buy")),
                                     .sell = read_integer(cow_prices.at("sell"))};

    const auto& chicken_prices = json.at("chicken_prices");
    config.chicken_prices = AnimalPrices{.buy = read_integer(chicken_prices.at("buy")),
                                         .sell = read_integer(chicken_prices.at("sell"))};

    config.quality_multipliers =
            json.at("quality_multipliers").get<std::map<CropQuality, double>>();

    const auto& crops = json.at("crops");
    if (!crops.is_array()) {
        throw InvalidCropError();
    }

    config.crops.clear();

    for (const auto& crop: crops) {
        const int type = read_integer(crop.at("type"));

        switch (type) {
            case static_cast<int>(CropType::STRAWBERRY):
            case static_cast<int>(CropType::GREEN_ONION):
            case static_cast<int>(CropType::POTATO):
            case static_cast<int>(CropType::PUMPKIN):
                break;
            default:
                throw InvalidCropError();
        }

        const CropRules rules{.growth_days = read_integer(crop.at("growth_days")),
                              .water_per_day = read_integer(crop.at("water_per_day")),
                              .base_gold_price = read_integer(crop.at("base_gold_price")),
                              .regrow_days = read_integer(crop.at("regrow_days"))};

        const auto result = config.crops.emplace(static_cast<CropType>(type), rules);

        if (!result.second) {
            throw InvalidCropError();
        }
    }

    config.max_cows = read_integer(json.at("max_cows"));
    config.max_chickens = read_integer(json.at("max_chickens"));
    config.robin_products_per_day = read_integer(json.at("robin_products_per_day"));

    config.max_gold_dropped = read_integer(json.at("max_gold_dropped"));
    config.skeleton = enemy_stats_from_json(json.at("skeleton"));
    config.skeleton_resurrection_ms = read_integer(json.at("skeleton_resurrection_ms"));
    config.orc = enemy_stats_from_json(json.at("orc"));
    config.vampire = enemy_stats_from_json(json.at("vampire"));
    config.skull = enemy_stats_from_json(json.at("skull"));

    if (!json.at("skull_flame_speed").is_number()) {
        throw InvalidSpeedError();
    }
    config.skull_flame_speed = json.at("skull_flame_speed").get<double>();

    const auto& spikes = json.at("spikes");
    config.spikes = SpikesConfig{.inactive_ms = read_integer(spikes.at("inactive_ms")),
                                 .active_ms = read_integer(spikes.at("active_ms")),
                                 .damage = read_integer(spikes.at("damage"))};

    const auto& flamethrower = json.at("flamethrower");
    if (!flamethrower.at("flame_speed").is_number()) {
        throw InvalidSpeedError();
    }
    config.flamethrower = FlamethrowerConfig{
            .inactive_ms = read_integer(flamethrower.at("inactive_ms")),
            .active_ms = read_integer(flamethrower.at("active_ms")),
            .flame_speed = flamethrower.at("flame_speed").get<double>(),
            .damage = read_integer(flamethrower.at("damage")),
            .shot_interval_ms = read_integer(flamethrower.at("shot_interval_ms"))};

    return config;
}

nlohmann::json GameSerializer::enemy_stats_to_json(const EnemyStats& stats) {
    return {{"damage_hp", stats.damage_hp},
            {"total_hp", stats.total_hp},
            {"base_speed", stats.base_speed},
            {"attack_range", stats.attack_range},
            {"attack_interval_ms", stats.attack_interval_ms},
            {"max_gold_dropped", stats.max_gold_dropped}};
}

EnemyStats GameSerializer::enemy_stats_from_json(const nlohmann::json& json) {
    if (!json.at("base_speed").is_number() || !json.at("attack_range").is_number()) {
        throw InvalidItemError();
    }

    return EnemyStats{.damage_hp = read_integer(json.at("damage_hp")),
                      .total_hp = read_integer(json.at("total_hp")),
                      .base_speed = json.at("base_speed").get<double>(),
                      .attack_range = json.at("attack_range").get<double>(),
                      .attack_interval_ms = read_integer(json.at("attack_interval_ms")),
                      .max_gold_dropped = read_integer(json.at("max_gold_dropped"))};
}

nlohmann::json GameSerializer::inventory_to_json(
        const std::vector<std::optional<ItemStack>>& slots) {
    nlohmann::json inventory = nlohmann::json::array();

    for (const std::optional<ItemStack>& slot: slots) {
        if (!slot.has_value()) {
            inventory.push_back(nullptr);
            continue;
        }
        nlohmann::json quality = nullptr;
        if (slot->item.get_quality().has_value()) {
            quality = static_cast<int>(slot->item.get_quality().value());
        }
        inventory.push_back({{"type", static_cast<int>(slot->item.get_type())},
                             {"quality", quality},
                             {"quantity", slot->quantity}});
    }
    return inventory;
}

std::vector<std::optional<ItemStack>> GameSerializer::inventory_from_json(
        const nlohmann::json& inventory) {
    if (!inventory.is_array()) {
        throw InvalidItemError();
    }
    std::vector<std::optional<ItemStack>> slots;
    for (const auto& slot: inventory) {
        if (slot.is_null()) {
            slots.emplace_back(std::nullopt);
            continue;
        }
        if (!slot.at("type").is_number_integer() || !slot.at("quantity").is_number_integer()) {
            throw InvalidItemError();
        }
        const int type = slot.at("type").get<int>();
        if (type <= static_cast<int>(ItemType::NONE) ||
            type > static_cast<int>(ItemType::PAINTING)) {
            throw InvalidItemError();
        }
        std::optional<CropQuality> quality = std::nullopt;
        if (!slot.at("quality").is_null()) {
            if (!slot.at("quality").is_number_integer()) {
                throw InvalidCropError();
            }
            const int value = slot.at("quality").get<int>();
            if (value < static_cast<int>(CropQuality::BASE) ||
                value > static_cast<int>(CropQuality::PERFECT)) {
                throw InvalidCropError();
            }
            quality = static_cast<CropQuality>(value);
        }
        const Item item(static_cast<ItemType>(type), quality);
        const int quantity = slot.at("quantity").get<int>();
        if (quantity <= 0 || quantity > item.get_stack_limit()) {
            throw InvalidQuantityError();
        }
        slots.emplace_back(ItemStack{item, quantity});
    }
    return slots;
}

nlohmann::json GameSerializer::player_stats_to_json(const PlayerStats& stats) {
    return {{"max_health", stats.max_health},
            {"max_energy", stats.max_energy},
            {"base_speed", stats.base_speed},
            {"attack_damage", stats.attack_damage},
            {"attack_range", stats.attack_range},
            {"attack_interval_ms", stats.attack_interval_ms},
            {"attack_energy_cost", stats.attack_energy_cost},
            {"mining_energy_cost", stats.mining_energy_cost},
            {"furniture_energy_cost", stats.furniture_energy_cost},
            {"animal_collection_energy_cost", stats.animal_collection_energy_cost}};
}

PlayerStats GameSerializer::player_stats_from_json(const nlohmann::json& json) {
    if (!json.at("base_speed").is_number() || !json.at("attack_range").is_number()) {
        throw InvalidItemError();
    }

    return PlayerStats{.max_health = read_integer(json.at("max_health")),
                       .max_energy = read_integer(json.at("max_energy")),
                       .base_speed = json.at("base_speed").get<double>(),
                       .attack_damage = read_integer(json.at("attack_damage")),
                       .attack_range = json.at("attack_range").get<double>(),
                       .attack_interval_ms = read_integer(json.at("attack_interval_ms")),
                       .attack_energy_cost = read_integer(json.at("attack_energy_cost")),
                       .mining_energy_cost = read_integer(json.at("mining_energy_cost")),
                       .furniture_energy_cost = read_integer(json.at("furniture_energy_cost")),
                       .animal_collection_energy_cost =
                               read_integer(json.at("animal_collection_energy_cost"))};
}

nlohmann::json GameSerializer::player_to_json(const PlayerSaveData& data) {
    const nlohmann::json inventory = GameSerializer::inventory_to_json(data.inventory);
    return {{"id", data.id},
            {"stats", player_stats_to_json(data.stats)},
            {"position", {{"x", data.position.x}, {"y", data.position.y}}},
            {"zone", {{"kind", static_cast<int>(data.zone.kind)}, {"level", data.zone.level}}},
            {"health", data.health},
            {"energy", data.energy},
            {"gold_coins", data.gold_coins},
            {"inventory", inventory}};
}

PlayerSaveData GameSerializer::player_from_json(const nlohmann::json& json) {
    const int id = json.at("id").get<int>();
    if (id < 0 || id > std::numeric_limits<PlayerId>::max()) {
        throw InvalidIndexError();
    }
    const auto& zone = json.at("zone");
    const int kind = zone.at("kind").get<int>();
    const int level = zone.at("level").get<int>();
    if (kind < static_cast<int>(ZoneKind::FARM) || kind > static_cast<int>(ZoneKind::CABIN)) {
        throw InvalidPositionError();
    }
    if (level < 0 || level > std::numeric_limits<uint8_t>::max()) {
        throw InvalidPositionError();
    }
    const auto& position = json.at("position");
    return PlayerSaveData{.id = static_cast<PlayerId>(id),
                          .stats = player_stats_from_json(json.at("stats")),
                          .position = WorldPosition{position.at("x").get<double>(),
                                                    position.at("y").get<double>()},
                          .zone = ZoneId{static_cast<ZoneKind>(kind), static_cast<uint8_t>(level)},
                          .health = json.at("health").get<int>(),
                          .energy = json.at("energy").get<int>(),
                          .gold_coins = json.at("gold_coins").get<int>(),
                          .inventory = GameSerializer::inventory_from_json(json.at("inventory"))};
}

int GameSerializer::read_integer(const nlohmann::json& value) {
    if (!value.is_number_integer()) {
        throw InvalidItemError();
    }
    return value.get<int>();
}

nlohmann::json GameSerializer::donation_set_to_json(const DonationSetSaveData& data) {
    nlohmann::json items = nlohmann::json::array();
    std::transform(
            data.required_items.begin(), data.required_items.end(), std::back_inserter(items),
            [&data](const auto& requirement) {
                return nlohmann::json({{"type", static_cast<int>(requirement.first)},
                                       {"required", requirement.second},
                                       {"donated", data.donated_items.at(requirement.first)}});
            });
    nlohmann::json minimum_quality = nullptr;
    if (data.minimum_quality.has_value()) {
        minimum_quality = static_cast<int>(data.minimum_quality.value());
    }
    return {{"items", items}, {"minimum_quality", minimum_quality}};
}

DonationSetSaveData GameSerializer::donation_set_from_json(const nlohmann::json& json) {
    const auto& items = json.at("items");
    if (!items.is_array()) {
        throw InvalidItemError();
    }
    DonationSetSaveData data{
            .required_items = {}, .donated_items = {}, .minimum_quality = std::nullopt};
    for (const auto& item: items) {
        const int type = read_integer(item.at("type"));
        if (type <= static_cast<int>(ItemType::NONE) ||
            type > static_cast<int>(ItemType::PAINTING)) {
            throw InvalidItemError();
        }
        const ItemType item_type = static_cast<ItemType>(type);
        if (data.required_items.count(item_type)) {
            throw InvalidItemError();
        }
        const int required = read_integer(item.at("required"));
        const int donated = read_integer(item.at("donated"));
        data.required_items.emplace(item_type, required);
        data.donated_items.emplace(item_type, donated);
    }
    const auto& quality = json.at("minimum_quality");
    if (!quality.is_null()) {
        const int value = read_integer(quality);
        if (value < static_cast<int>(CropQuality::BASE) ||
            value > static_cast<int>(CropQuality::PERFECT)) {
            throw InvalidCropError();
        }
        data.minimum_quality = static_cast<CropQuality>(value);
    }
    return data;
}

int GameSerializer::read_combat_integer(const nlohmann::json& value) {
    if (!value.is_number_integer()) {
        throw InvalidIndexError();
    }
    return value.get<int>();
}

std::map<int, std::set<int>> GameSerializer::read_defeated(const nlohmann::json& groups) {
    if (!groups.is_array()) {
        throw InvalidIndexError();
    }
    std::map<int, std::set<int>> defeated;
    for (const auto& group: groups) {
        if (!group.is_array() || group.size() != 2 || !group.at(1).is_array()) {
            throw InvalidIndexError();
        }
        const int group_id = read_combat_integer(group.at(0));
        if (defeated.count(group_id)) {
            throw InvalidIndexError();
        }
        std::set<int> enemies;
        for (const auto& enemy: group.at(1)) {
            const int enemy_id = read_combat_integer(enemy);
            if (!enemies.insert(enemy_id).second) {
                throw InvalidIndexError();
            }
        }
        defeated.emplace(group_id, enemies);
    }
    return defeated;
}

nlohmann::json GameSerializer::combat_progress_to_json(const CombatProgressSaveData& data) {
    return {{"last_skeleton_room", data.last_skeleton_room},
            {"consecutive_skeleton_rooms", data.consecutive_skeleton_rooms},
            {"defeated_vampires", data.defeated_vampires},
            {"defeated_orcs", data.defeated_orcs},
            {"skeletons_completed", data.skeletons_completed},
            {"vampires_completed", data.vampires_completed},
            {"orcs_completed", data.orcs_completed},
            {"skull_completed", data.skull_completed},
            {"room_has_skull", data.room_has_skull},
            {"received_enemy_damage", data.received_enemy_damage}};
}

CombatProgressSaveData GameSerializer::combat_progress_from_json(const nlohmann::json& json) {
    return CombatProgressSaveData{
            .last_skeleton_room = read_combat_integer(json.at("last_skeleton_room")),
            .consecutive_skeleton_rooms =
                    read_combat_integer(json.at("consecutive_skeleton_rooms")),
            .defeated_vampires = read_defeated(json.at("defeated_vampires")),
            .defeated_orcs = read_defeated(json.at("defeated_orcs")),
            .skeletons_completed = json.at("skeletons_completed").get<bool>(),
            .vampires_completed = json.at("vampires_completed").get<bool>(),
            .orcs_completed = json.at("orcs_completed").get<bool>(),
            .skull_completed = json.at("skull_completed").get<bool>(),
            .room_has_skull = json.at("room_has_skull").get<bool>(),
            .received_enemy_damage = json.at("received_enemy_damage").get<bool>()};
}

PlayerId GameSerializer::read_player_id(const nlohmann::json& value) {
    const int id = read_integer(value);
    if (id < 0 || id > UINT8_MAX) {
        throw InvalidIndexError();
    }
    return static_cast<PlayerId>(id);
}

nlohmann::json GameSerializer::community_center_to_json(const CommunityCenterSaveData& data) {
    nlohmann::json combat_progress = nlohmann::json::array();
    std::transform(
            data.combat_progress.begin(), data.combat_progress.end(),
            std::back_inserter(combat_progress), [](const auto& entry) {
                return nlohmann::json(
                        {{"player_id", entry.first},
                         {"progress", GameSerializer::combat_progress_to_json(entry.second)}});
            });
    nlohmann::json rewarded_players = nlohmann::json::array();
    std::transform(data.rewarded_players.begin(), data.rewarded_players.end(),
                   std::back_inserter(rewarded_players), [](const auto& entry) {
                       return nlohmann::json({{"set_type", static_cast<int>(entry.first)},
                                              {"players", entry.second}});
                   });
    return {{"crops", GameSerializer::donation_set_to_json(data.crops)},
            {"minerals", GameSerializer::donation_set_to_json(data.minerals)},
            {"animal_products", GameSerializer::donation_set_to_json(data.animal_products)},
            {"donated_gold", data.donated_gold},
            {"money_completion_day", data.money_completion_day},
            {"combat_progress", combat_progress},
            {"rewarded_players", rewarded_players}};
}

CommunityCenterSaveData GameSerializer::community_center_from_json(const nlohmann::json& json) {
    CommunityCenterSaveData data{
            .crops = GameSerializer::donation_set_from_json(json.at("crops")),
            .minerals = GameSerializer::donation_set_from_json(json.at("minerals")),
            .animal_products = GameSerializer::donation_set_from_json(json.at("animal_products")),
            .donated_gold = read_integer(json.at("donated_gold")),
            .money_completion_day = read_integer(json.at("money_completion_day")),
            .combat_progress = {},
            .rewarded_players = {}};
    const auto& combat_progress = json.at("combat_progress");
    if (!combat_progress.is_array()) {
        throw InvalidItemError();
    }
    for (const auto& entry: combat_progress) {
        const PlayerId id = read_player_id(entry.at("player_id"));
        if (data.combat_progress.count(id)) {
            throw InvalidIndexError();
        }
        data.combat_progress.emplace(
                id, GameSerializer::combat_progress_from_json(entry.at("progress")));
    }
    const auto& rewarded_players = json.at("rewarded_players");
    if (!rewarded_players.is_array()) {
        throw InvalidItemError();
    }
    for (const auto& entry: rewarded_players) {
        const int type = read_integer(entry.at("set_type"));
        if (type < static_cast<int>(CommunitySetType::CROPS) ||
            type > static_cast<int>(CommunitySetType::MONEY)) {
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
        for (const auto& player: players) {
            const PlayerId id = read_player_id(player);
            if (!recipients.insert(id).second) {
                throw InvalidIndexError();
            }
        }
        data.rewarded_players.emplace(set_type, recipients);
    }
    return data;
}

nlohmann::json GameSerializer::chicken_to_json(const ChickenSaveData& data) {
    return {{"id", data.id},
            {"position", {{"x", data.position.x}, {"y", data.position.y}}},
            {"time_since_last_production", data.time_since_last_production},
            {"available_eggs", data.available_eggs}};
}

nlohmann::json GameSerializer::cow_to_json(const CowSaveData& data) {
    return {{"id", data.id},
            {"position", {{"x", data.position.x}, {"y", data.position.y}}},
            {"time_since_last_production", data.time_since_last_production}};
}


uint16_t GameSerializer::read_animal_id(const nlohmann::json& value) {
    const int id = read_integer(value);
    if (id < 0 || id > UINT16_MAX) {
        throw InvalidIndexError();
    }
    return static_cast<uint16_t>(id);
}

Position GameSerializer::read_tile_position(const nlohmann::json& json) {
    const int x = read_integer(json.at("x"));
    const int y = read_integer(json.at("y"));
    if (x < INT16_MIN || x > INT16_MAX || y < INT16_MIN || y > INT16_MAX) {
        throw InvalidPositionError();
    }
    return Position{static_cast<int16_t>(x), static_cast<int16_t>(y)};
}

ChickenSaveData GameSerializer::chicken_from_json(const nlohmann::json& json) {
    return ChickenSaveData{
            .id = read_animal_id(json.at("id")),
            .position = read_tile_position(json.at("position")),
            .time_since_last_production = read_integer(json.at("time_since_last_production")),
            .available_eggs = read_integer(json.at("available_eggs"))};
}

CowSaveData GameSerializer::cow_from_json(const nlohmann::json& json) {
    return CowSaveData{
            .id = read_animal_id(json.at("id")),
            .position = read_tile_position(json.at("position")),
            .time_since_last_production = read_integer(json.at("time_since_last_production"))};
}

int GameSerializer::read_crop_integer(const nlohmann::json& value) {
    if (!value.is_number_integer()) {
        throw InvalidCropError();
    }
    return value.get<int>();
}

nlohmann::json GameSerializer::crop_to_json(const CropSaveData& data) {
    return {{"type", static_cast<int>(data.type)},
            {"crop_growth_days", data.crop_growth_days},
            {"water_per_day", data.water_per_day},
            {"base_gold_price", data.base_gold_price},
            {"crop_age", data.crop_age},
            {"time_from_last_water", data.time_from_last_water},
            {"accumulated_watering_delay", data.accumulated_watering_delay},
            {"regrow_days", data.regrow_days}};
}

CropSaveData GameSerializer::crop_from_json(const nlohmann::json& json) {
    const int type = read_crop_integer(json.at("type"));
    if (type < static_cast<int>(CropType::STRAWBERRY) ||
        type > static_cast<int>(CropType::PUMPKIN)) {
        throw InvalidCropError();
    }

    return CropSaveData{
            .type = static_cast<CropType>(type),
            .crop_growth_days = read_crop_integer(json.at("crop_growth_days")),
            .water_per_day = read_crop_integer(json.at("water_per_day")),
            .base_gold_price = read_crop_integer(json.at("base_gold_price")),
            .crop_age = read_crop_integer(json.at("crop_age")),
            .time_from_last_water = read_crop_integer(json.at("time_from_last_water")),
            .accumulated_watering_delay = read_crop_integer(json.at("accumulated_watering_delay")),
            .regrow_days = read_crop_integer(json.at("regrow_days"))};
}

nlohmann::json GameSerializer::soil_to_json(const SoilSaveData& data) {
    nlohmann::json crop = nullptr;

    if (data.planted_crop.has_value()) {
        crop = GameSerializer::crop_to_json(data.planted_crop.value());
    }

    return {{"is_treated", data.is_treated}, {"planted_crop", crop}};
}

SoilSaveData GameSerializer::soil_from_json(const nlohmann::json& json) {
    SoilSaveData data{.is_treated = json.at("is_treated").get<bool>(),
                      .planted_crop = std::nullopt};

    const auto& crop = json.at("planted_crop");
    if (!crop.is_null()) {
        data.planted_crop = GameSerializer::crop_from_json(crop);
    }

    return data;
}

nlohmann::json GameSerializer::chest_to_json(const ChestSaveData& data) {
    return {{"position", {{"x", data.position.x}, {"y", data.position.y}}},
            {"width", data.width},
            {"height", data.height},
            {"inventory", GameSerializer::inventory_to_json(data.inventory)}};
}

ChestSaveData GameSerializer::chest_from_json(const nlohmann::json& json) {
    if (!json.at("width").is_number_integer() || !json.at("height").is_number_integer()) {
        throw InvalidPositionError();
    }

    const auto& position = json.at("position");

    return ChestSaveData{.position = WorldPosition{position.at("x").get<double>(),
                                                   position.at("y").get<double>()},
                         .width = json.at("width").get<int>(),
                         .height = json.at("height").get<int>(),
                         .inventory = GameSerializer::inventory_from_json(json.at("inventory"))};
}

nlohmann::json GameSerializer::bed_to_json(const BedSaveData& data) {
    return {{"owner_id", data.owner_id},
            {"position", {{"x", data.position.x}, {"y", data.position.y}}},
            {"width", data.width},
            {"height", data.height}};
}

BedSaveData GameSerializer::bed_from_json(const nlohmann::json& json) {
    if (!json.at("width").is_number_integer() || !json.at("height").is_number_integer()) {
        throw InvalidPositionError();
    }

    const auto& position = json.at("position");

    return BedSaveData{.owner_id = read_player_id(json.at("owner_id")),
                       .position = WorldPosition{position.at("x").get<double>(),
                                                 position.at("y").get<double>()},
                       .width = json.at("width").get<int>(),
                       .height = json.at("height").get<int>()};
}

nlohmann::json GameSerializer::decoration_to_json(const DecorationSaveData& data) {
    return {{"type", static_cast<int>(data.type)},
            {"position", {{"x", data.position.x}, {"y", data.position.y}}},
            {"width", data.width},
            {"height", data.height}};
}

DecorationSaveData GameSerializer::decoration_from_json(const nlohmann::json& json) {
    const int type = read_integer(json.at("type"));

    if (type <= static_cast<int>(ItemType::NONE) || type > static_cast<int>(ItemType::PAINTING)) {
        throw InvalidItemError();
    }

    if (!json.at("width").is_number_integer() || !json.at("height").is_number_integer()) {
        throw InvalidPositionError();
    }

    const auto& position = json.at("position");

    return DecorationSaveData{.type = static_cast<ItemType>(type),
                              .position = WorldPosition{position.at("x").get<double>(),
                                                        position.at("y").get<double>()},
                              .width = json.at("width").get<int>(),
                              .height = json.at("height").get<int>()};
}

nlohmann::json GameSerializer::cabin_to_json(const CabinSaveData& data) {
    nlohmann::json beds = nlohmann::json::array();
    nlohmann::json chests = nlohmann::json::array();
    nlohmann::json decorations = nlohmann::json::array();

    std::transform(data.beds.begin(), data.beds.end(), std::back_inserter(beds),
                   [](const auto& bed) { return nlohmann::json(bed_to_json(bed)); });

    std::transform(data.chests.begin(), data.chests.end(), std::back_inserter(chests),
                   [](const auto& chest) { return nlohmann::json(chest_to_json(chest)); });

    std::transform(
            data.decorations.begin(), data.decorations.end(), std::back_inserter(decorations),
            [](const auto& decoration) { return nlohmann::json(decoration_to_json(decoration)); });

    return {{"width", data.width},
            {"height", data.height},
            {"beds", beds},
            {"chests", chests},
            {"decorations", decorations}};
}

CabinSaveData GameSerializer::cabin_from_json(const nlohmann::json& json) {
    if (!json.at("width").is_number_integer() || !json.at("height").is_number_integer()) {
        throw InvalidPositionError();
    }

    const auto& beds = json.at("beds");
    const auto& chests = json.at("chests");
    const auto& decorations = json.at("decorations");

    if (!beds.is_array() || !chests.is_array() || !decorations.is_array()) {
        throw InvalidItemError();
    }

    CabinSaveData data{.width = json.at("width").get<int>(),
                       .height = json.at("height").get<int>(),
                       .beds = {},
                       .chests = {},
                       .decorations = {}};

    for (const auto& bed: beds) {
        data.beds.push_back(bed_from_json(bed));
    }

    for (const auto& chest: chests) {
        data.chests.push_back(chest_from_json(chest));
    }

    for (const auto& decoration: decorations) {
        data.decorations.push_back(decoration_from_json(decoration));
    }

    return data;
}

nlohmann::json GameSerializer::farm_to_json(const FarmSaveData& data) {
    nlohmann::json soil_blocks = nlohmann::json::array();
    nlohmann::json chickens = nlohmann::json::array();
    nlohmann::json cows = nlohmann::json::array();
    nlohmann::json pasture = nlohmann::json::array();
    nlohmann::json chests = nlohmann::json::array();
    nlohmann::json decorations = nlohmann::json::array();

    for (const auto& row: data.soil_blocks) {
        nlohmann::json saved_row = nlohmann::json::array();
        std::transform(row.begin(), row.end(), std::back_inserter(saved_row),
                       [](const auto& soil) { return nlohmann::json(soil_to_json(soil)); });
        soil_blocks.push_back(saved_row);
    }

    std::transform(data.chickens.begin(), data.chickens.end(), std::back_inserter(chickens),
                   [](const auto& chicken) { return nlohmann::json(chicken_to_json(chicken)); });

    std::transform(data.cows.begin(), data.cows.end(), std::back_inserter(cows),
                   [](const auto& cow) { return nlohmann::json(cow_to_json(cow)); });

    std::transform(data.pasture.begin(), data.pasture.end(), std::back_inserter(pasture),
                   [](const Position position) {
                       return nlohmann::json({{"x", position.x}, {"y", position.y}});
                   });

    std::transform(data.chests.begin(), data.chests.end(), std::back_inserter(chests),
                   [](const auto& chest) { return nlohmann::json(chest_to_json(chest)); });

    std::transform(
            data.decorations.begin(), data.decorations.end(), std::back_inserter(decorations),
            [](const auto& decoration) { return nlohmann::json(decoration_to_json(decoration)); });

    return {{"max_cows", data.max_cows},
            {"max_chickens", data.max_chickens},
            {"width", data.width},
            {"height", data.height},
            {"soil_blocks", soil_blocks},
            {"chickens", chickens},
            {"cows", cows},
            {"pasture", pasture},
            {"next_animal_id", data.next_animal_id},
            {"chests", chests},
            {"decorations", decorations},
            {"cabin", cabin_to_json(data.cabin)}};
}

FarmSaveData GameSerializer::farm_from_json(const nlohmann::json& json) {
    for (const char* field:
         {"soil_blocks", "chickens", "cows", "pasture", "chests", "decorations"}) {
        if (!json.at(field).is_array()) {
            throw InvalidItemError();
        }
    }

    FarmSaveData data{.max_cows = read_integer(json.at("max_cows")),
                      .max_chickens = read_integer(json.at("max_chickens")),
                      .width = read_integer(json.at("width")),
                      .height = read_integer(json.at("height")),
                      .soil_blocks = {},
                      .chickens = {},
                      .cows = {},
                      .pasture = {},
                      .next_animal_id = read_animal_id(json.at("next_animal_id")),
                      .chests = {},
                      .decorations = {},
                      .cabin = cabin_from_json(json.at("cabin"))};

    for (const auto& row: json.at("soil_blocks")) {
        if (!row.is_array()) {
            throw InvalidItemError();
        }

        data.soil_blocks.emplace_back();
        for (const auto& soil: row) {
            data.soil_blocks.back().push_back(soil_from_json(soil));
        }
    }

    for (const auto& chicken: json.at("chickens")) {
        data.chickens.push_back(chicken_from_json(chicken));
    }

    for (const auto& cow: json.at("cows")) {
        data.cows.push_back(cow_from_json(cow));
    }

    for (const auto& position: json.at("pasture")) {
        data.pasture.push_back(read_tile_position(position));
    }

    for (const auto& chest: json.at("chests")) {
        data.chests.push_back(chest_from_json(chest));
    }

    for (const auto& decoration: json.at("decorations")) {
        data.decorations.push_back(decoration_from_json(decoration));
    }

    return data;
}
