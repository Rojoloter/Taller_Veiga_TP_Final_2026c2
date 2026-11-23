#include "mine_room.h"

#include <utility>
#include "../../server_error.h"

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
        case MineralType::COAL: return Item(ItemType::COAL);
        case MineralType::LAPIS_LAZULI: return Item(ItemType::LAPIS_LAZULI);
        case MineralType::SILVER: return Item(ItemType::SILVER);
        case MineralType::GOLD: return Item(ItemType::GOLD);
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
std::mt19937& generator, ItemInventory& destination) {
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
    for (auto& row : mineral_rocks) {
        for (auto& rock : row) {
            rock.reset();
        }
    }
}

void MineRoom::place_chest(const int x, const int y, const int gold_coins) {
    check_valid_coordinates(x, y);
    const WorldPosition position{x + 0.5, y + 0.5};
    for (const MineChest& chest : chests) {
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
    for (const VampireType tipo: {VampireType::WOMAN, VampireType::MAN}) {
        check_valid_position(pair.get_vampire(tipo).get_position());
        assign_id(pair.get_vampire(tipo));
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
    std::vector<EnemySpot> enemigos;
    const auto agregar = [&enemigos](const Enemy& enemigo, EnemyKind tipo) {
        enemigos.push_back({enemigo.get_id(), tipo, enemigo.get_position(), enemigo.is_alive()});
    };
    for (const Skeleton& esqueleto: skeletons) {
        agregar(esqueleto, EnemyKind::SKELETON);
    }
    for (const auto& [id, grupo]: orc_groups) {
        for (int i = 0; i < grupo.get_size(); ++i) {
            agregar(grupo.get_orc(i), EnemyKind::ORC);
        }
    }
    for (const auto& [id, pareja]: vampire_pairs) {
        agregar(pareja.get_vampire(VampireType::WOMAN), EnemyKind::VAMPIRE_WOMAN);
        agregar(pareja.get_vampire(VampireType::MAN), EnemyKind::VAMPIRE_MAN);
    }
    if (skull) {
        agregar(*skull, EnemyKind::SKULL);
    }
    return enemigos;
}

void MineRoom::clear_creatures() {
    skeletons.clear();
    skull.reset();
    orc_groups.clear();
    vampire_pairs.clear();
    flames.clear();
    loot_drops.clear();
}
