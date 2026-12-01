#include "mine.h"

#include <algorithm>
#include <cstdlib>
#include <utility>

#include "../../server_error.h"

#include "coal_rock.h"
#include "gold_rock.h"
#include "lapis_rock.h"
#include "silver_rock.h"

Mine::Mine(const CaveConfig& config, const int initial_group_id):
        config(config), next_group_id(initial_group_id) {
    if (initial_group_id < 1) {
        throw InvalidIndexError();
    }
}

int Mine::get_next_group_id() const { return next_group_id; }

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
                                            const int duration, std::mt19937& generator,
                                            ItemInventory& destination) {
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
    for (const MapObject& object: room_map.get_objects()) {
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

int Mine::create_orc_group(const int level, const EnemyStats& stats,
                           const std::vector<WorldPosition>& positions) {
    check_valid_level(level);
    const int id = next_group_id;
    OrcGroup group(id, stats, positions);
    rooms[level - 1].add_orc_group(std::move(group));
    next_group_id++;
    return id;
}

int Mine::create_vampire_pair(const int level, const EnemyStats& stats,
                              const WorldPosition woman_position,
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

namespace {

// Hacia dónde tira un lanzallamas: baldosa vecina caminable
std::optional<std::pair<double, double>> flame_direction(const Zone& zone, const int x,
                                                         const int y) {
    const std::pair<int, int> directions[] = {{0, 1}, {0, -1}, {1, 0}, {-1, 0}};
    for (const auto& [dx, dy]: directions) {
        if (zone.can_walk(static_cast<int16_t>(x + dx), static_cast<int16_t>(y + dy))) {
            return std::make_pair(static_cast<double>(dx), static_cast<double>(dy));
        }
    }
    return std::nullopt;
}

WorldPosition tile_center(const int x, const int y) { return {x + 0.5, y + 0.5}; }

// Si la baldosa está en la entrada o la escalera, o al lado: ahí no va un cofre
bool near_an_exit(const Zone& zone, const int x, const int y) {
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            const auto object =
                    zone.object_at(static_cast<int16_t>(x + dx), static_cast<int16_t>(y + dy));
            if (object &&
                (object->type == ObjectType::CAVE_EXIT || object->type == ObjectType::STAIRS)) {
                return true;
            }
        }
    }
    return false;
}

}  // namespace

void Mine::place_traps(const int level, const Zone& room_map) {
    check_valid_level(level);
    MineRoom& room = rooms[level - 1];
    const SpikesConfig& spikes = config.spikes;
    const FlamethrowerConfig& flamethrower = config.flamethrower;
    for (const MapObject& object: room_map.get_objects()) {
        const WorldPosition center = tile_center(object.x, object.y);
        if (object.type == ObjectType::SPIKES) {
            room.add_spike_trap(
                    SpikeTrap(center, spikes.inactive_ms, spikes.active_ms, spikes.damage));
        } else if (object.type == ObjectType::FLAMETHROWER) {
            const auto direction = flame_direction(room_map, object.x, object.y);
            if (!direction) {
                continue;  // encerrado entre paredes: no tiene hacia dónde tirar
            }
            const FlamethrowerStats stats{direction->first, direction->second,
                                          flamethrower.flame_speed, flamethrower.damage,
                                          flamethrower.shot_interval_ms};
            room.add_flamethrower(FlamethrowerTrap(center, flamethrower.inactive_ms,
                                                   flamethrower.active_ms, stats));
        }
    }
}

void Mine::populate_level(const int level, const Zone& room_map, std::mt19937& generator) {
    regenerate_minerals(level, room_map, generator);  // también valida el nivel
    MineRoom& room = rooms[level - 1];
    room.clear_creatures();
    room.clear_chests();

    std::set<std::pair<int, int>> taken;
    place_random_chest(level, room_map, generator, taken);

    std::vector<MapObject> spawns;
    for (const MapObject& object: room_map.get_objects()) {
        if (object.type == ObjectType::ENEMY_SPAWN) {
            spawns.push_back(object);
        }
    }
    if (spawns.empty()) {
        return;
    }
    // Desde el nivel 2 hay una calavera por sala, en uno de los spawns (al azar).
    std::optional<size_t> skull_spawn;
    if (level >= SKULL_FROM_LEVEL) {
        std::uniform_int_distribution<size_t> random_index(0, spawns.size() - 1);
        skull_spawn = random_index(generator);
    }
    for (size_t i = 0; i < spawns.size(); ++i) {
        if (skull_spawn && i == *skull_spawn) {
            const auto tiles =
                    free_tiles_around(room_map, room, spawns[i].x, spawns[i].y, 1, taken);
            if (!tiles.empty()) {
                std::uniform_real_distribution<double> distribution(0.0, 1.0);
                const FlameType flame = distribution(generator) < GREEN_FLAME_PROBABILITY ?
                                                FlameType::GREEN :
                                                FlameType::BLUE;
                room.set_skull(Skull(config.skull, flame, config.skull_flame_speed, tiles[0]));
            }
            continue;
        }
        spawn_enemies_at(level, spawns[i], room_map, generator, taken);
    }
}

Mine::SpawnKind Mine::random_spawn_kind(const int level, std::mt19937& generator) {
    // Porcentajes de esqueleto y orcos; el resto, vampiros.
    int skeleton_percent = 20;
    int orc_percent = 40;
    if (level <= 3) {
        skeleton_percent = 70;
        orc_percent = 30;
    } else if (level <= 6) {
        skeleton_percent = 40;
        orc_percent = 40;
    }
    std::uniform_int_distribution<int> roll(1, 100);
    const int value = roll(generator);
    if (value <= skeleton_percent) {
        return SpawnKind::SKELETON;
    }
    if (value <= skeleton_percent + orc_percent) {
        return SpawnKind::ORCS;
    }
    return SpawnKind::VAMPIRES;
}

std::vector<WorldPosition> Mine::free_tiles_around(const Zone& room_map, const MineRoom& room,
                                                   const int x, const int y, const size_t amount,
                                                   std::set<std::pair<int, int>>& taken) {
    std::vector<WorldPosition> free_tiles;
    // De a circulos: primero el spawn, después las 8 vecinas, después las de distancia 2.
    for (int radius = 0; radius <= SPAWN_RADIUS && free_tiles.size() < amount; ++radius) {
        for (int dy = -radius; dy <= radius && free_tiles.size() < amount; ++dy) {
            for (int dx = -radius; dx <= radius && free_tiles.size() < amount; ++dx) {
                if (std::max(std::abs(dx), std::abs(dy)) != radius) {
                    continue;
                }
                const int tile_x = x + dx;
                const int tile_y = y + dy;
                // can_walk da false fuera de la zona: después ya se puede preguntar por la roca.
                if (!room_map.can_walk(static_cast<int16_t>(tile_x),
                                       static_cast<int16_t>(tile_y)) ||
                    room.has_mineral_rock(tile_x, tile_y) || taken.count({tile_x, tile_y}) > 0) {
                    continue;
                }
                taken.insert({tile_x, tile_y});
                free_tiles.push_back(tile_center(tile_x, tile_y));
            }
        }
    }
    return free_tiles;
}

void Mine::spawn_enemies_at(const int level, const MapObject& spawn, const Zone& room_map,
                            std::mt19937& generator, std::set<std::pair<int, int>>& taken) {
    MineRoom& room = rooms[level - 1];
    switch (random_spawn_kind(level, generator)) {
        case SpawnKind::SKELETON: {
            const auto tiles = free_tiles_around(room_map, room, spawn.x, spawn.y, 1, taken);
            if (!tiles.empty()) {
                room.add_skeleton(
                        Skeleton(config.skeleton, config.skeleton_resurrection_ms, tiles[0]));
            }
            break;
        }
        case SpawnKind::ORCS: {
            std::uniform_int_distribution<int> orc_count(MIN_ORCS, MAX_ORCS);
            const auto tiles = free_tiles_around(room_map, room, spawn.x, spawn.y,
                                                 orc_count(generator), taken);
            if (static_cast<int>(tiles.size()) >= MIN_ORCS) {
                create_orc_group(level, config.orc, tiles);
            }
            break;
        }
        case SpawnKind::VAMPIRES: {
            const auto tiles = free_tiles_around(room_map, room, spawn.x, spawn.y, 2, taken);
            if (tiles.size() == 2) {
                create_vampire_pair(level, config.vampire, tiles[0], tiles[1]);
            }
            break;
        }
    }
}

bool Mine::spawn_orc_pack(const int level, const Zone& room_map, const int x, const int y,
                          std::mt19937& generator, std::set<std::pair<int, int>> taken) {
    check_valid_level(level);
    MineRoom& room = rooms[level - 1];
    // Donde ya hay un enemigo (vivo o caído) no aparece otro.
    for (const EnemySpot& enemy: room.get_enemies()) {
        taken.insert({static_cast<int>(std::floor(enemy.position.x)),
                      static_cast<int>(std::floor(enemy.position.y))});
    }
    std::uniform_int_distribution<int> orc_count(MIN_ORCS, MAX_ORCS);
    const auto tiles = free_tiles_around(room_map, room, x, y,
                                         static_cast<size_t>(orc_count(generator)), taken);
    if (static_cast<int>(tiles.size()) < MIN_ORCS) {
        return false;  // no hay lugar para una manada
    }
    create_orc_group(level, config.orc, tiles);
    return true;
}

void Mine::place_random_chest(const int level, const Zone& room_map, std::mt19937& generator,
                              std::set<std::pair<int, int>>& taken) {
    std::uniform_real_distribution<double> chance(0.0, 1.0);
    if (chance(generator) >= CHEST_PROBABILITY) {
        return;
    }
    MineRoom& room = rooms[level - 1];
    std::vector<std::pair<int, int>> free_tiles;
    for (int y = 0; y < room_map.get_height(); ++y) {
        for (int x = 0; x < room_map.get_width(); ++x) {
            const auto tx = static_cast<int16_t>(x);
            const auto ty = static_cast<int16_t>(y);
            if (room_map.can_walk(tx, ty) && !room_map.object_at(tx, ty) &&
                !room.has_mineral_rock(x, y) && !near_an_exit(room_map, x, y)) {
                free_tiles.emplace_back(x, y);
            }
        }
    }
    if (free_tiles.empty()) {
        return;
    }
    std::uniform_int_distribution<size_t> pick(0, free_tiles.size() - 1);
    const auto [x, y] = free_tiles[pick(generator)];
    std::uniform_int_distribution<int> gold(MIN_CHEST_GOLD_PER_LEVEL * level,
                                            MAX_CHEST_GOLD_PER_LEVEL * level);
    room.place_chest(x, y, gold(generator));
    taken.insert({x, y});  // ningún enemigo aparece encima
}
