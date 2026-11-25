#include "player_serialize.h"
#include "../../common/message.h"
#include "../server_error.h"
#include <limits>

nlohmann::json PlayerSerializer::to_json(const PlayerSaveData& data) {
    nlohmann::json inventory = nlohmann::json::array();

    for (const std::optional<ItemStack>& slot : data.inventory) {
        if (!slot.has_value()) {
            inventory.push_back(nullptr);
            continue;
        }
        nlohmann::json quality = nullptr;
        if (slot->item.get_quality().has_value()) {
            quality = static_cast<int>(slot->item.get_quality().value());
        }
        inventory.push_back({
            {"type", static_cast<int>(slot->item.get_type())},
            {"quality", quality},
            {"quantity", slot->quantity}});
    }
    return {
        {"id", data.id},
        {"stats", {
                {"max_health", data.stats.max_health},
                {"max_energy", data.stats.max_energy},
                {"base_speed", data.stats.base_speed},
                {"attack_damage", data.stats.attack_damage},
                {"attack_range", data.stats.attack_range},
                {"attack_interval_ms", data.stats.attack_interval_ms},
                {"attack_energy_cost", data.stats.attack_energy_cost},
                {"mining_energy_cost", data.stats.mining_energy_cost},
                {"furniture_energy_cost", data.stats.furniture_energy_cost},
                {"animal_collection_energy_cost", data.stats.animal_collection_energy_cost}
        }},
        {"position", {
                {"x", data.position.x},
                {"y", data.position.y}
        }},
        {"zone", {
                {"kind", static_cast<int>(data.zone.kind)},
                {"level", data.zone.level}
        }},
        {"health", data.health},
        {"energy", data.energy},
        {"gold_coins", data.gold_coins},
        {"inventory", inventory}
    };
}

std::vector<std::optional<ItemStack>> PlayerSerializer::inventory_from_json(const nlohmann::json& inventory) {
    if (!inventory.is_array()) {
        throw InvalidItemError();
    }
    std::vector<std::optional<ItemStack>> slots;
    for (const auto& slot : inventory) {
        if (slot.is_null()) {
            slots.emplace_back(std::nullopt);
            continue;
        }
        if (!slot.at("type").is_number_integer() || !slot.at("quantity").is_number_integer()) {
            throw InvalidItemError();
        }
        const int type = slot.at("type").get<int>();
        if (type <= static_cast<int>(ItemType::NONE) || type > static_cast<int>(ItemType::PAINTING)) {
            throw InvalidItemError();
        }
        std::optional<CropQuality> quality = std::nullopt;
        if (!slot.at("quality").is_null()) {
            if (!slot.at("quality").is_number_integer()) {
                throw InvalidCropError();
            }
            const int value = slot.at("quality").get<int>();
            if (value < static_cast<int>(CropQuality::BASE) || value > static_cast<int>(CropQuality::PERFECT)) {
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

PlayerSaveData PlayerSerializer::from_json(const nlohmann::json& json) {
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
    const auto& stats = json.at("stats");
    const auto& position = json.at("position");
    return PlayerSaveData{
        .id = static_cast<PlayerId>(id),
        .stats = PlayerStats{
            .max_health = stats.at("max_health").get<int>(),
            .max_energy = stats.at("max_energy").get<int>(),
            .base_speed = stats.at("base_speed").get<double>(),
            .attack_damage = stats.at("attack_damage").get<int>(),
            .attack_range = stats.at("attack_range").get<double>(),
            .attack_interval_ms = stats.at("attack_interval_ms").get<int>(),
            .attack_energy_cost = stats.at("attack_energy_cost").get<int>(),
            .mining_energy_cost = stats.at("mining_energy_cost").get<int>(),
            .furniture_energy_cost = stats.at("furniture_energy_cost").get<int>(),
            .animal_collection_energy_cost = stats.at("animal_collection_energy_cost").get<int>()
        },
        .position = WorldPosition{
            position.at("x").get<double>(),
            position.at("y").get<double>()
        },
        .zone = ZoneId{
            static_cast<ZoneKind>(kind),
            static_cast<uint8_t>(level)
        },
        .health = json.at("health").get<int>(),
        .energy = json.at("energy").get<int>(),
        .gold_coins = json.at("gold_coins").get<int>(),
        .inventory = inventory_from_json(json.at("inventory"))
    };
}
