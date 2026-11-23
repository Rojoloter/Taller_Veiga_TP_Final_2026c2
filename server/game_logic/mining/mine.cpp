#include "mine.h"

#include <utility>
#include "coal_rock.h"
#include "lapis_rock.h"
#include "silver_rock.h"
#include "gold_rock.h"
#include "../../server_error.h"

void Mine::check_valid_level(const int level) const {
    if (level < 1 || static_cast<std::size_t>(level) > rooms.size()) {
        throw MineLevelNotExistentError();
    }
}

std::unique_ptr<MineralRock> Mine::create_random_rock(const int level, std::mt19937& generator) {
    int total_weight = COAL_WEIGHT + LAPIS_WEIGHT + SILVER_WEIGHT;
    if (level >= 5) {
        total_weight += GOLD_WEIGHT;
    }
    std::uniform_int_distribution<int> distribution(1, total_weight);
    const int choice = distribution(generator);
    if (choice <= COAL_WEIGHT) {
        return std::make_unique<CoalRock>();
    }
    if (choice <= COAL_WEIGHT + LAPIS_WEIGHT) {
        return std::make_unique<LapisRock>();
    }
    if (choice <= COAL_WEIGHT + LAPIS_WEIGHT + SILVER_WEIGHT) {
        return std::make_unique<SilverRock>();
    }
    return std::make_unique<GoldRock>();
}

void Mine::place_mineral_rock(const int level, const int x, const int y,
                              std::unique_ptr<MineralRock> rock) {
    check_valid_level(level);
    if (rock != nullptr) {
        if (rock->get_type() == MineralType::GOLD && level < 5) {
            throw GoldBeforeLevelFiveError();
        }
        rooms[level - 1].place_mineral_rock(x, y, std::move(rock));
    }
}

void Mine::add_room(int width, int height) {
    if (rooms.size() >= MAX_ROOMS) {
        throw MaxLevelsError();
    }
    rooms.emplace_back(width, height);
}

std::optional<MiningResult> Mine::mine_rock(const int level, const int x, const int y,
                                            const int duration, std::mt19937& generator, ItemInventory& destination) {
    check_valid_level(level);
    return rooms[level - 1].mine_rock(x, y, duration, generator, destination);
}

void Mine::regenerate_minerals(const int level, const Zone& room_map, std::mt19937& generator) {
    check_valid_level(level);
    if (room_map.get_kind() != ZoneKind::CAVE) {
        throw InvalidPositionError();
    }
    MineRoom& room = rooms[level - 1];
    room.clear_mineral_rocks();
    for (const MapObject& object : room_map.get_objects()) {
        if (object.type == ObjectType::ORE_SPAWN) {
            room.place_mineral_rock(object.x, object.y, create_random_rock(level, generator));
        }
    }
}

void Mine::place_chest(const int level, const int x, const int y, const int gold_coins) {
    check_valid_level(level);
    rooms[level - 1].place_chest(x, y, gold_coins);
}

MineChest& Mine::get_chest(const int level, const int index) {
    check_valid_level(level);
    return rooms[level - 1].get_chest(index);
}

void Mine::drop_enemy_loot(const int level, Enemy& enemy, std::mt19937& generator) {
    check_valid_level(level);
    rooms[level - 1].drop_enemy_loot(enemy, generator);
}

LootDrop& Mine::get_loot_drop(const int level, const int index) {
    check_valid_level(level);
    return rooms[level - 1].get_loot_drop(index);
}

int Mine::create_orc_group(const int level, const EnemyStats& stats, const std::vector<WorldPosition>& positions) {
    check_valid_level(level);
    const int id = next_group_id;
    OrcGroup group(id, stats, positions);
    rooms[level - 1].add_orc_group(std::move(group));
    next_group_id++;
    return id;
}

int Mine::create_vampire_pair(const int level, const EnemyStats& stats, const WorldPosition woman_position,
    const WorldPosition man_position) {

    check_valid_level(level);
    const int id = next_group_id;
    VampirePair pair(id, stats, woman_position, man_position);
    rooms[level - 1].add_vampire_pair(std::move(pair));
    next_group_id++;
    return id;
}

OrcGroup& Mine::get_orc_group(const int level, const int group_id) {
    check_valid_level(level);
    return rooms[level - 1].get_orc_group(group_id);
}

VampirePair& Mine::get_vampire_pair(const int level, const int pair_id) {
    check_valid_level(level);
    return rooms[level - 1].get_vampire_pair(pair_id);
}

const MineRoom& Mine::get_room(const int level) const {
    check_valid_level(level);
    return rooms[level - 1];
}

bool Mine::has_mineral_rock(const int level, const int x, const int y) const {
    check_valid_level(level);
    return rooms[level - 1].has_mineral_rock(x, y);
}

MineRoom& Mine::get_room(const int level) {
    check_valid_level(level);
    return rooms[level - 1];
}
