#include "mine_room.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "../../server_error.h"
#include "../player.h"

MineRoom::MineRoom(const int width, const int height): width(width), height(height) {
    if (width <= 0 || height <= 0) {
        throw InvalidPositionError();
    }
    mineral_rocks.resize(height);
    for (auto& row: mineral_rocks) {
        row.resize(width);
    }
}

void MineRoom::check_valid_coordinates(const int x, const int y) const {
    if (x < 0 || x >= width || y < 0 || y >= height) {
        throw InvalidPositionError();
    }
}

void MineRoom::check_valid_position(const WorldPosition position) const {
    if (position.x < 0.0 || position.x >= width || position.y < 0.0 || position.y >= height) {
        throw InvalidPositionError();
    }
}

Item MineRoom::get_mineral_item(const MineralType type) {
    switch (type) {
        case MineralType::COAL:
            return Item(ItemType::COAL);
        case MineralType::LAPIS_LAZULI:
            return Item(ItemType::LAPIS_LAZULI);
        case MineralType::SILVER:
            return Item(ItemType::SILVER);
        case MineralType::GOLD:
            return Item(ItemType::GOLD);
        default:
            throw InvalidMineralError();
    }
}

void MineRoom::place_mineral_rock(const int x, const int y, std::unique_ptr<MineralRock> rock) {
    check_valid_coordinates(x, y);
    if (mineral_rocks[y][x] == nullptr) {
        mineral_rocks[y][x] = std::move(rock);
    }
}

std::optional<MiningResult> MineRoom::mine_rock(const int x, const int y, const int duration,
                                                std::mt19937& generator,
                                                ItemInventory& destination) {
    check_valid_coordinates(x, y);
    if (mineral_rocks[y][x] == nullptr) {
        return std::nullopt;
    }
    mineral_rocks[y][x]->mine(duration);
    if (!mineral_rocks[y][x]->is_mined()) {
        return std::nullopt;
    }
    const Item item = get_mineral_item(mineral_rocks[y][x]->get_type());
    destination.check_available_space(item, 1);
    const MiningResult result = mineral_rocks[y][x]->extract(generator);
    if (result.mineral.has_value()) {
        destination.add_item(item, 1);
    }
    mineral_rocks[y][x].reset();
    return result;
}

bool MineRoom::has_mineral_rock(const int x, const int y) const {
    check_valid_coordinates(x, y);
    return mineral_rocks[y][x] != nullptr;
}

void MineRoom::clear_mineral_rocks() {
    for (auto& row: mineral_rocks) {
        for (auto& rock: row) {
            rock.reset();
        }
    }
}

void MineRoom::place_chest(const int x, const int y, const int gold_coins) {
    check_valid_coordinates(x, y);
    const WorldPosition position{x + 0.5, y + 0.5};
    for (const MineChest& chest: chests) {
        const WorldPosition existing = chest.get_position();
        if (existing.x == position.x && existing.y == position.y) {
            throw InvalidPositionError();
        }
    }
    chests.emplace_back(MineChest(position, gold_coins));
}

MineChest& MineRoom::get_chest(const int index) {
    if (index < 0 || static_cast<std::size_t>(index) >= chests.size()) {
        throw InvalidIndexError();
    }

    return chests[index];
}

void MineRoom::drop_enemy_loot(Enemy& enemy, std::mt19937& generator) {
    const WorldPosition position = enemy.get_position();
    check_valid_position(position);
    const std::optional<EnemyLoot> loot = enemy.drop_loot(generator);
    if (loot.has_value()) {
        loot_drops.emplace_back(LootDrop(position, loot.value()));
    }
}

LootDrop& MineRoom::get_loot_drop(const int index) {
    if (index < 0 || static_cast<std::size_t>(index) >= loot_drops.size()) {
        throw InvalidIndexError();
    }
    return loot_drops[index];
}

void MineRoom::add_orc_group(OrcGroup group) {
    const int id = group.get_id();
    if (orc_groups.count(id)) {
        throw InvalidGroupIDError();
    }
    for (int i = 0; i < group.get_size(); i++) {
        check_valid_position(group.get_orc(i).get_position());
        assign_id(group.get_orc(i));
    }
    orc_groups.emplace(id, std::move(group));
}

void MineRoom::add_vampire_pair(VampirePair pair) {
    const int id = pair.get_id();
    if (vampire_pairs.count(id)) {
        throw InvalidGroupIDError();
    }
    for (const VampireType type: {VampireType::WOMAN, VampireType::MAN}) {
        check_valid_position(pair.get_vampire(type).get_position());
        assign_id(pair.get_vampire(type));
    }
    vampire_pairs.emplace(id, std::move(pair));
}

OrcGroup& MineRoom::get_orc_group(const int group_id) {
    if (!orc_groups.count(group_id)) {
        throw InvalidGroupIDError();
    }
    return orc_groups.find(group_id)->second;
}

VampirePair& MineRoom::get_vampire_pair(const int pair_id) {
    if (!vampire_pairs.count(pair_id)) {
        throw InvalidGroupIDError();
    }
    return vampire_pairs.find(pair_id)->second;
}

std::vector<RockTile> MineRoom::get_rocks() const {
    std::vector<RockTile> rocks;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            if (mineral_rocks[y][x] != nullptr) {
                rocks.push_back({x, y, mineral_rocks[y][x]->get_type()});
            }
        }
    }
    return rocks;
}

void MineRoom::assign_id(Enemy& enemy) { enemy.set_id(next_enemy_id++); }

void MineRoom::add_skeleton(Skeleton skeleton) {
    check_valid_position(skeleton.get_position());
    assign_id(skeleton);
    skeletons.push_back(std::move(skeleton));
}

void MineRoom::set_skull(Skull new_skull) {
    if (skull.has_value()) {
        throw RoomAlreadyHasSkullError();
    }
    check_valid_position(new_skull.get_position());
    assign_id(new_skull);
    skull.emplace(std::move(new_skull));
}

void MineRoom::add_spike_trap(SpikeTrap trap) {
    check_valid_position(trap.get_position());
    spike_traps.push_back(std::move(trap));
}

void MineRoom::add_flamethrower(FlamethrowerTrap trap) {
    check_valid_position(trap.get_position());
    flamethrowers.push_back(std::move(trap));
}

void MineRoom::add_flame(Flame flame) { flames.push_back(std::move(flame)); }

std::vector<EnemySpot> MineRoom::get_enemies() const {
    std::vector<EnemySpot> enemies;
    const auto add = [&enemies](const Enemy& enemy, EnemyKind kind) {
        enemies.push_back({enemy.get_id(), kind, enemy.get_position(), enemy.is_alive(),
                           enemy.get_current_hp(), enemy.get_max_hp(), enemy.is_attacking()});
    };
    for (const Skeleton& skeleton: skeletons) {
        add(skeleton, EnemyKind::SKELETON);
    }
    for (const auto& [id, group]: orc_groups) {
        for (int i = 0; i < group.get_size(); ++i) {
            add(group.get_orc(i), EnemyKind::ORC);
        }
    }
    for (const auto& [id, pair]: vampire_pairs) {
        add(pair.get_vampire(VampireType::WOMAN), EnemyKind::VAMPIRE_WOMAN);
        add(pair.get_vampire(VampireType::MAN), EnemyKind::VAMPIRE_MAN);
    }
    if (skull) {
        add(*skull, EnemyKind::SKULL);
    }
    return enemies;
}

void MineRoom::clear_creatures() {
    skeletons.clear();
    skull.reset();
    orc_groups.clear();
    vampire_pairs.clear();
    flames.clear();
    loot_drops.clear();
    blood_stains.clear();
}

bool MineRoom::hit_enemy_at(int x, int y, int damage, std::mt19937& generator) {
    if (!living_enemy_at(x, y)) {
        return false;
    }
    strike_enemy_at(x, y, damage, generator);
    return true;
}

std::optional<EnemyDefeat> MineRoom::strike_enemy_at(int x, int y, int damage,
                                                     std::mt19937& generator) {
    const std::optional<EnemySpot> target = living_enemy_at(x, y);  // con su kind e id
    if (!target) {
        return std::nullopt;
    }
    int group_id = 0;
    bool murio = false;
    switch (target->kind) {
        case EnemyKind::SKELETON: {
            Skeleton& skeleton = find_skeleton(target->id);
            damage_enemy(skeleton, damage, generator);
            murio = !skeleton.is_alive();
            break;
        }
        case EnemyKind::ORC: {
            Orc& orc = find_orc(target->id);
            damage_enemy(orc, damage, generator);
            murio = !orc.is_alive();
            group_id = group_of_orc(target->id);
            break;
        }
        case EnemyKind::VAMPIRE_WOMAN:
        case EnemyKind::VAMPIRE_MAN:
            group_id = hit_vampire(target->id, damage, generator);
            murio = !living_enemy_at(x, y);
            break;
        case EnemyKind::SKULL:
            break;  // no se puede matar
    }
    if (!murio) {
        return std::nullopt;
    }
    return EnemyDefeat{target->kind, target->id, group_id};
}

std::optional<EnemySpot> MineRoom::living_enemy_at(const int x, const int y) const {
    for (const EnemySpot& enemy: get_enemies()) {
        if (enemy.alive && static_cast<int>(std::floor(enemy.position.x)) == x &&
            static_cast<int>(std::floor(enemy.position.y)) == y) {
            return enemy;
        }
    }
    return std::nullopt;
}

bool MineRoom::has_living_enemy_at(const int x, const int y) const {
    return living_enemy_at(x, y).has_value();
}

Skeleton& MineRoom::find_skeleton(const int id) {
    const auto it =
            std::find_if(skeletons.begin(), skeletons.end(),
                         [id](const Skeleton& skeleton) { return skeleton.get_id() == id; });
    if (it == skeletons.end()) {
        throw InvalidIndexError();
    }
    return *it;
}

Orc& MineRoom::find_orc(const int id) {
    for (auto& [group_id, group]: orc_groups) {
        for (int i = 0; i < group.get_size(); ++i) {
            if (group.get_orc(i).get_id() == id) {
                return group.get_orc(i);
            }
        }
    }
    throw InvalidIndexError();
}

int MineRoom::group_of_orc(const int id) const {
    for (const auto& [group_id, group]: orc_groups) {
        for (int i = 0; i < group.get_size(); ++i) {
            if (group.get_orc(i).get_id() == id) {
                return group_id;
            }
        }
    }
    throw InvalidIndexError();
}

int MineRoom::hit_vampire(const int id, const int damage, std::mt19937& generator) {
    for (auto& [pair_id, pair]: vampire_pairs) {
        for (const VampireType type: {VampireType::WOMAN, VampireType::MAN}) {
            Vampire& vampire = pair.get_vampire(type);
            if (vampire.get_id() == id) {
                pair.receive_damage(type, damage);  // si muere, el otro entra en frenesí
                if (!vampire.is_alive()) {
                    drop_enemy_loot(vampire, generator);
                }
                return pair_id;
            }
        }
    }
    throw InvalidIndexError();
}

void MineRoom::damage_enemy(Enemy& enemy, const int damage, std::mt19937& generator) {
    enemy.receive_damage(damage);
    if (!enemy.is_alive()) {
        drop_enemy_loot(enemy, generator);
    }
}

bool MineRoom::collect_loot_at(const int x, const int y, Player& player) {
    bool collected = false;
    for (LootDrop& drop: loot_drops) {
        const WorldPosition position = drop.get_position();
        if (static_cast<int>(std::floor(position.x)) != x ||
            static_cast<int>(std::floor(position.y)) != y) {
            continue;
        }
        try {
            drop.collect_by(player);
        } catch (const FullInventoryError&) {
            continue;  // el mineral del orco no entra: queda en el piso
        }
        collected = collected || drop.is_collected();
    }
    loot_drops.erase(std::remove_if(loot_drops.begin(), loot_drops.end(),
                                    [](const LootDrop& drop) { return drop.is_collected(); }),
                     loot_drops.end());
    return collected;
}

void MineRoom::for_each_walker(const std::function<void(Enemy&)>& action) {
    for (Skeleton& skeleton: skeletons) {
        action(skeleton);
    }
    for (auto& [id, group]: orc_groups) {
        for (int i = 0; i < group.get_size(); ++i) {
            action(group.get_orc(i));
        }
    }
    for (auto& [id, pair]: vampire_pairs) {
        action(pair.get_vampire(VampireType::WOMAN));
        action(pair.get_vampire(VampireType::MAN));
    }
}

bool MineRoom::is_walkable(const Zone& room_map, const WorldPosition position) const {
    const int x = static_cast<int>(std::floor(position.x));
    const int y = static_cast<int>(std::floor(position.y));
    return room_map.can_walk(static_cast<int16_t>(x), static_cast<int16_t>(y)) &&
           !has_mineral_rock(x, y);
}

void MineRoom::step_towards(Enemy& enemy, const WorldPosition target, const int dt_ms,
                            const Zone& room_map) {
    const WorldPosition from = enemy.get_position();
    const double dx = target.x - from.x;
    const double dy = target.y - from.y;
    const double distance = std::hypot(dx, dy);
    if (distance == 0.0) {
        return;
    }
    const double step = std::min(distance, enemy.get_speed() * dt_ms / 1000.0);
    // Primero derecho hacia el jugador; si hay pared, solo en x o solo en y.
    std::vector<WorldPosition> options{
            {from.x + dx / distance * step, from.y + dy / distance * step}};
    if (dx != 0.0) {
        options.push_back({from.x + (dx > 0 ? step : -step), from.y});
    }
    if (dy != 0.0) {
        options.push_back({from.x, from.y + (dy > 0 ? step : -step)});
    }
    const auto walkable = std::find_if(
            options.begin(), options.end(),
            [this, &room_map](const WorldPosition& next) { return is_walkable(room_map, next); });
    if (walkable != options.end()) {
        enemy.move_towards(*walkable, dt_ms);
    }
}

const RoomTarget* MineRoom::nearest_target(const WorldPosition from,
                                           const std::vector<RoomTarget>& targets,
                                           const double max_distance) {
    const RoomTarget* nearest = nullptr;
    double nearest_distance = max_distance;
    for (const RoomTarget& target: targets) {
        const double distance = std::hypot(target.position.x - from.x, target.position.y - from.y);
        if (distance <= nearest_distance) {
            nearest = &target;
            nearest_distance = distance;
        }
    }
    return nearest;
}

void MineRoom::chase_and_attack(Enemy& enemy, const int dt_ms,
                                const std::vector<RoomTarget>& targets, const Zone& room_map,
                                std::vector<EnemyHit>& hits) {
    const WorldPosition position = enemy.get_position();
    const RoomTarget* nearest = nearest_target(position, targets, CHASE_RADIUS);
    if (nearest == nullptr) {
        enemy.set_attacking(false);  // nadie cerca: se queda quieto
        return;
    }
    const double distance =
            std::hypot(nearest->position.x - position.x, nearest->position.y - position.y);
    const bool in_range = distance <= enemy.get_attack_range();
    enemy.set_attacking(in_range);
    if (in_range) {
        // En su alcance: le pega (o espera el cooldown), sin moverse.
        const int damage = enemy.attack(nearest->position);
        if (damage > 0) {
            hits.push_back({nearest->player, damage});
        }
        return;
    }
    step_towards(enemy, nearest->position, dt_ms, room_map);
}

RoomTickResult MineRoom::tick(const int dt_ms, const std::vector<RoomTarget>& targets,
                              const Zone& room_map) {
    RoomTickResult result;
    const auto tile_of = [](const WorldPosition position) {
        return std::make_pair(static_cast<int>(std::floor(position.x)),
                              static_cast<int>(std::floor(position.y)));
    };
    for_each_walker([&](Enemy& enemy) {
        const bool was_alive = enemy.is_alive();
        const bool was_attacking = enemy.is_attacking();
        const auto tile_before = tile_of(enemy.get_position());
        enemy.add_time(dt_ms);  // el cooldown y, si está muerto, la resurrección
        if (enemy.is_alive()) {
            chase_and_attack(enemy, dt_ms, targets, room_map, result.hits);
        }
        // Al cliente le llegan baldosas: solo cambia si pasó a otra (o murió,
        // revivió, o entró/salió de su rango de ataque).
        if (was_alive != enemy.is_alive() || tile_before != tile_of(enemy.get_position()) ||
            was_attacking != enemy.is_attacking()) {
            result.changed = true;
        }
    });
    // La calavera no camina: le dispara al más cercano si lo tiene a su alcance.
    if (skull) {
        skull->add_time(dt_ms);
        const RoomTarget* nearest =
                nearest_target(skull->get_position(), targets, skull->get_attack_range());
        if (nearest != nullptr) {
            if (std::optional<Flame> flame = skull->shoot(nearest->position)) {
                flames.push_back(std::move(*flame));
            }
        }
    }
    return result;
}

std::set<PlayerId> MineRoom::tick_hazards(const int dt_ms, const std::vector<Player*>& players,
                                          const Zone& room_map) {
    std::map<PlayerId, int> health_before;
    for (const Player* player: players) {
        health_before[player->get_id()] = player->get_health();
    }
    for (FlamethrowerTrap& trap: flamethrowers) {
        trap.add_time(dt_ms);
        if (std::optional<Flame> flame = trap.shoot()) {
            flames.push_back(std::move(*flame));
        }
    }
    for (Flame& flame: flames) {
        flame.add_time(dt_ms);
        flame.stop_if_blocked(room_map);
        for (Player* player: players) {
            flame.hit(*player);  // si lo toca, le pega y se apaga
        }
    }
    flames.erase(std::remove_if(flames.begin(), flames.end(),
                                [](const Flame& flame) { return !flame.is_active(); }),
                 flames.end());
    for (SpikeTrap& trap: spike_traps) {
        trap.add_time(dt_ms);
        for (Player* player: players) {
            trap.hit(*player);  // activos y encima: una vez por ciclo
        }
    }
    std::set<PlayerId> hurt;
    for (const Player* player: players) {
        if (player->get_health() < health_before[player->get_id()]) {
            hurt.insert(player->get_id());
        }
    }
    return hurt;
}

std::optional<int> MineRoom::chest_index_at(const int x, const int y) const {
    for (size_t i = 0; i < chests.size(); ++i) {
        const WorldPosition position = chests[i].get_position();
        if (static_cast<int>(std::floor(position.x)) == x &&
            static_cast<int>(std::floor(position.y)) == y) {
            return static_cast<int>(i);
        }
    }
    return std::nullopt;
}

bool MineRoom::has_chest_at(const int x, const int y) const {
    return chest_index_at(x, y).has_value();
}

void MineRoom::clear_chests() { chests.clear(); }

void MineRoom::notify_blood(const WorldPosition position) {
    blood_stains.push_back({position, BLOOD_DURATION_MS});
    for (auto& [id, pair]: vampire_pairs) {
        pair.notify_blood(position);  // cada vampiro decide si está cerca y muerto
    }
}

void MineRoom::tick_blood(const int dt_ms) {
    for (BloodStain& stain: blood_stains) {
        stain.remaining_ms -= dt_ms;
    }
    blood_stains.erase(std::remove_if(blood_stains.begin(), blood_stains.end(),
                                      [](const BloodStain& stain) {
                                        return stain.remaining_ms <= 0;}), blood_stains.end());
}

const std::vector<BloodStain>& MineRoom::get_blood_stains() const { return blood_stains; }
