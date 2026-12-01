#include "player.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include "../../common/game/walking.h"
#include "../../common/messages/player_events.h"
#include "../server_error.h"

Player::Player(const PlayerStats& stats, const PlayerId player_id,
               const WorldPosition initial_position, const ZoneId zone, const int gold_coins):
        stats(stats),
        player_id(player_id),
        player_position(initial_position),
        health(stats.max_health),
        energy(stats.max_energy),
        // Tantos casilleros como manda el protocolo (INVENTORY_SLOTS, de
        // messages/types.h): así el inventario y la barra del cliente siempre coinciden.
        inventory(static_cast<int>(INVENTORY_SLOTS)),
        zone(zone),
        gold_coins(gold_coins),
        attack_cooldown_ms(0),
        step_cooldown_ms(0) {
    validate_state();
    inventory.add_item(Item(ItemType::PICKAXE), 1);
    inventory.add_item(Item(ItemType::WATERING_CAN), 1);
    inventory.add_item(Item(ItemType::SHOVEL), 1);
    inventory.add_item(Item(ItemType::SWORD), 1);
    inventory.add_item(Item(ItemType::BED), 1);
}

Player::Player(const PlayerSaveData& data):
        stats(data.stats),
        player_id(data.id),
        player_position(data.position),
        health(data.health),
        energy(data.energy),
        inventory(data.inventory),
        zone(data.zone),
        gold_coins(data.gold_coins),
        attack_cooldown_ms(0),
        step_cooldown_ms(0) {
    validate_state();
}

void Player::validate_state() const {
    if (stats.max_health <= 0 || stats.attack_damage < 0 || health < 0) {
        throw InvalidHpError();
    }
    if (stats.max_energy <= 0 || energy < 0 || stats.attack_energy_cost < 0 ||
        stats.mining_energy_cost < 0 || stats.furniture_energy_cost < 0 ||
        stats.animal_collection_energy_cost < 0) {
        throw InvalidEnergyError();
    }
    if (stats.base_speed <= 0.0) {
        throw InvalidSpeedError();
    }
    if (gold_coins < 0) {
        throw InvalidGoldError();
    }
    if (stats.attack_range <= 0.0) {
        throw InvalidAttackRangeError();
    }
    if (stats.attack_interval_ms <= 0) {
        throw InvalidTimeError();
    }
    if (inventory.get_capacity() != static_cast<int>(INVENTORY_SLOTS)) {
        throw InvalidIndexError();
    }
}

WorldPosition Player::get_position() const { return player_position; }

ZoneId Player::get_zone() const { return zone; }

WorldPosition Player::position_after(const Direction direction, const int miliseconds) const {
    if (miliseconds < 0) {
        throw InvalidTimeError();
    }
    const double distance = get_speed() * (miliseconds / 1000.0);
    WorldPosition next = player_position;
    switch (direction) {
        case Direction::UP:
            next.y -= distance;
            break;
        case Direction::DOWN:
            next.y += distance;
            break;
        case Direction::LEFT:
            next.x -= distance;
            break;
        case Direction::RIGHT:
            next.x += distance;
            break;
        default:
            throw InvalidMovementError();
    }
    return next;
}

void Player::move(const Direction direction, const int miliseconds) {
    player_position = position_after(direction, miliseconds);
}

void Player::teleport(const ZoneId new_zone, const WorldPosition position) {
    zone = new_zone;
    player_position = position;
}


bool Player::is_unconscious() const { return health <= 0 || energy <= 0; }

const ItemInventory& Player::get_inventory() const { return inventory; }

void Player::receive_damage(const int damage) {
    if (damage < 0) {
        throw InvalidHpError();
    }
    if (damage >= health) {
        health = 0;
    } else {
        health -= damage;
    }
}

void Player::spend_energy(const int amount) {
    if (amount < 0) {
        throw InvalidEnergyError();
    }
    if (amount >= energy) {
        energy = 0;
    } else {
        energy -= amount;
    }
}

bool Player::is_wounded() const {
    return !is_unconscious() && health <= stats.max_health * WOUNDED_HEALTH_RATIO;
}

int Player::action_energy_cost(const int base_cost) const {
    return is_wounded() ? base_cost * 2 : base_cost;
}

void Player::spend_action_energy(const int base_cost) {
    spend_energy(action_energy_cost(base_cost));
}

int Player::get_health() const { return health; }

int Player::get_energy() const { return energy; }

double Player::get_speed() const {
    if (is_unconscious()) {
        return 0.0;
    }
    if (is_exhausted()) {
        return stats.base_speed * 0.5;
    }
    return stats.base_speed;
}

double Player::get_effectiveness() const {
    if (is_unconscious()) {
        return 0.0;
    }
    if (is_wounded()) {
        return 0.5;
    }
    return 1.0;
}

void Player::rest(const bool slept_in_bed) {
    if (slept_in_bed) {
        health = stats.max_health;
        energy = stats.max_energy;
    } else {
        health = stats.max_health / 2;
        energy = stats.max_energy / 2;
        if (health < 1) {
            health = 1;
        }
        if (energy < 1) {
            energy = 1;
        }
    }
}

int Player::get_gold_coins() const { return gold_coins; }

void Player::add_gold_coins(const int amount) {
    if (amount < 0) {
        throw InvalidGoldError();
    }
    gold_coins += amount;
}

void Player::spend_gold_coins(const int amount) {
    if (amount < 0) {
        throw InvalidGoldError();
    }
    if (amount > gold_coins) {
        throw InsufficientGoldError();
    }
    gold_coins -= amount;
}

void Player::buy_item(const Item& item, const int quantity, const int item_price) {
    if (item_price < 0) {
        throw InvalidGoldError();
    }
    if (quantity <= 0) {
        throw InvalidQuantityError();
    }
    if (item_price * quantity > gold_coins) {
        throw InsufficientGoldError();
    }
    inventory.add_item(item, quantity);
    gold_coins -= quantity * item_price;
}

void Player::sell_item(const int slot, const int quantity, const int item_price) {
    if (item_price < 0) {
        throw InvalidGoldError();
    }
    const std::optional<ItemStack>& stack = inventory.get_slot(slot);
    if (!stack.has_value()) {
        throw EmptySlotError();
    }
    if (!stack->item.can_be_given()) {
        throw UnsellableItemError();
    }
    inventory.remove_item(slot, quantity);
    gold_coins += quantity * item_price;
}

void Player::donate_to(DonationSet& donation_set, const int slot, const int quantity) {
    if (quantity <= 0) {
        throw InvalidQuantityError();
    }
    const std::optional<ItemStack>& stack = inventory.get_slot(slot);
    if (!stack.has_value()) {
        throw EmptySlotError();
    }
    if (quantity > stack->quantity) {
        throw InsufficientItemsError();
    }
    donation_set.donate(stack->item, quantity);
    inventory.remove_item(slot, quantity);
}

PlayerId Player::get_id() const { return player_id; }

void Player::receive_items(const std::vector<ItemStack>& items) { inventory.add_items(items); }

void Player::increase_max_stats(const int percentage) {
    if (percentage <= 0) {
        throw InvalidQuantityError();
    }
    stats.max_health += stats.max_health * percentage / 100;
    stats.max_energy += stats.max_energy * percentage / 100;
}

ItemInventory& Player::get_inventory() { return inventory; }

int Player::get_max_health() const { return stats.max_health; }

int Player::get_max_energy() const { return stats.max_energy; }

void Player::set_health(const int amount) {
    if (amount < 0) {
        throw InvalidHpError();
    }
    health = amount;
}

void Player::set_energy(const int amount) {
    if (amount < 0) {
        throw InvalidEnergyError();
    }
    energy = amount;
}

void Player::collect_eggs_from(Farm& farm, const uint8_t chicken_index) {
    if (is_unconscious() || energy < action_energy_cost(stats.animal_collection_energy_cost)) {
        return;
    }
    const int quantity = farm.get_available_eggs(chicken_index);
    if (quantity == 0) {
        return;
    }
    inventory.add_item(Item(ItemType::EGG), quantity);
    farm.collect_chicken_eggs(chicken_index);
    spend_action_energy(stats.animal_collection_energy_cost);
}

void Player::collect_milk_from(Farm& farm, const uint8_t cow_index) {
    if (is_unconscious() || energy < action_energy_cost(stats.animal_collection_energy_cost)) {
        return;
    }
    if (!farm.is_cow_ready_to_milk(cow_index)) {
        return;
    }
    inventory.add_item(Item(ItemType::MILK), 1);
    farm.collect_cow_milk(cow_index);
    spend_action_energy(stats.animal_collection_energy_cost);
}

int Player::attack(const WorldPosition target) {
    if (is_unconscious() || attack_cooldown_ms > 0 || energy < stats.attack_energy_cost) {
        return 0;
    }
    const double distance = std::hypot(target.x - player_position.x, target.y - player_position.y);
    if (distance > stats.attack_range) {
        return 0;
    }
    const int damage = static_cast<int>(stats.attack_damage * get_effectiveness());
    spend_energy(stats.attack_energy_cost);
    attack_cooldown_ms = stats.attack_interval_ms;
    return damage;
}

void Player::add_time(const int time) {
    if (time < 0) {
        throw InvalidTimeError();
    }
    attack_cooldown_ms = std::max(0, attack_cooldown_ms - time);
    step_cooldown_ms = std::max(0, step_cooldown_ms - time);
}

bool Player::is_exhausted() const {
    return !is_unconscious() && energy <= stats.max_energy * EXHAUSTED_ENERGY_RATIO;
}

bool Player::can_step() const { return !is_unconscious() && step_cooldown_ms == 0; }

void Player::take_step() {
    // Lo que puede adelantarse un paso por la red (y por lo que dura un tick).
    constexpr int MARGEN_RED_MS = 50;
    const PlayerCondition condicion =
            is_exhausted() ? PlayerCondition::EXHAUSTED : PlayerCondition::AWAKE;
    step_cooldown_ms = static_cast<int>(step_duration_ms(condicion)) - MARGEN_RED_MS;
}

std::optional<MiningResult> Player::mine_rock_in(Mine& mine, const int level, const int x,
                                                 const int y, const int duration,
                                                 std::mt19937& generator) {
    if (duration < 0) {
        throw InvalidTimeError();
    }
    if (zone.kind != ZoneKind::CAVE || level != static_cast<int>(zone.level) + 1) {
        return std::nullopt;
    }
    if (is_unconscious() || duration == 0 || energy < stats.mining_energy_cost) {
        return std::nullopt;
    }
    const double player_tile_x = std::floor(player_position.x);
    const double player_tile_y = std::floor(player_position.y);
    if (std::abs(x - player_tile_x) > 1.0 || std::abs(y - player_tile_y) > 1.0) {
        return std::nullopt;
    }
    if (!mine.has_mineral_rock(level, x, y)) {
        return std::nullopt;  // picar el aire no cansa
    }
    const int effective_duration = static_cast<int>(duration * get_effectiveness());
    if (effective_duration == 0) {
        return std::nullopt;
    }
    // Puede lanzar FullInventoryError al terminar la roca: entonces no gasta energía.
    const std::optional<MiningResult> result =
            mine.mine_rock(level, x, y, effective_duration, generator, inventory);
    // Cada golpe cansa, haya terminado la roca o no.
    spend_energy(stats.mining_energy_cost);
    return result;
}

void Player::open_mine_chest(MineChest& chest) {
    if (is_unconscious()) {
        return;
    }
    add_gold_coins(chest.collect_gold_coins());
}

void Player::place_furniture_in(Cabin& cabin, const int slot, const WorldPosition position,
                                const int width, const int height) {
    if (is_unconscious() || energy < action_energy_cost(stats.furniture_energy_cost)) {
        return;
    }
    const std::optional<ItemStack>& selected = inventory.get_slot(slot);
    if (!selected.has_value()) {
        throw EmptySlotError();
    }
    const ItemType type = selected->item.get_type();
    switch (type) {
        case ItemType::BED: {
            cabin.place_bed(Bed(player_id, position, width, height));
            break;
        }
        case ItemType::CHEST: {
            cabin.place_chest(Chest(position, width, height));
            break;
        }
        default: {
            cabin.place_decoration(Decoration(type, position, width, height));
            break;
        }
    }
    inventory.remove_item(slot, 1);
    spend_action_energy(stats.furniture_energy_cost);
}

void Player::place_furniture_in(Farm& farm, const Zone& farm_map, const int slot,
                                const WorldPosition position, const int width, const int height) {
    if (zone.kind != ZoneKind::FARM || is_unconscious() ||
        energy < action_energy_cost(stats.furniture_energy_cost)) {
        return;
    }
    const std::optional<ItemStack>& selected = inventory.get_slot(slot);
    if (!selected.has_value()) {
        throw EmptySlotError();
    }
    const ItemType type = selected->item.get_type();
    if (type == ItemType::CHEST) {
        farm.place_chest(Chest(position, width, height), farm_map);
    } else {
        farm.place_decoration(Decoration(type, position, width, height), farm_map);
    }
    inventory.remove_item(slot, 1);
    spend_action_energy(stats.furniture_energy_cost);
}

PlayerSaveData Player::get_save_data() const {
    PlayerSaveData data{.id = player_id,
                        .stats = stats,
                        .position = player_position,
                        .zone = zone,
                        .health = health,
                        .energy = energy,
                        .gold_coins = gold_coins,
                        .inventory = {}};
    for (int slot = 0; slot < inventory.get_capacity(); slot++) {
        data.inventory.push_back(inventory.get_slot(slot));
    }
    return data;
}
