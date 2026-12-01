#include "server/game_logic/mining/mine.h"

#include <algorithm>
#include <memory>
#include <random>
#include <set>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "common/game/mineral_type.h"
#include "common/map/map.h"
#include "common/messages/types.h"
#include "server/config/game_config.h"
#include "server/game_logic/enemies/orc_group.h"
#include "server/game_logic/enemies/skeleton.h"
#include "server/game_logic/enemies/skull.h"
#include "server/game_logic/enemies/vampire_pair.h"
#include "server/game_logic/inventory/item_inventory.h"
#include "server/game_logic/mining/coal_rock.h"
#include "server/game_logic/mining/gold_rock.h"
#include "server/game_logic/mining/mine_chest.h"
#include "server/game_logic/mining/mine_room.h"
#include "server/game_logic/player.h"
#include "server/game_logic/traps/flamethrower_trap.h"
#include "server/game_logic/traps/spike_trap.h"
#include "server/server_error.h"

namespace {

// daño, vida, velocidad, rango de ataque, intervalo entre ataques (ms)
const EnemyStats STATS{5, 20, 1.0, 1.0, 1000};

// La calavera dispara hasta 6 baldosas.
const EnemyStats SKULL_STATS{5, 1, 1.0, 6.0, 1000};

// Un nivel de caverna de 10x10 (todo caminable) con un spawn de enemigos en cada lugar indicado.
Zone cave_with_spawns(const std::vector<std::pair<int16_t, int16_t>>& spawns) {
    Zone zone(ZoneKind::CAVE, 10, 10);
    for (const auto& [x, y]: spawns) {
        zone.add_object({ObjectType::ENEMY_SPAWN, x, y});
    }
    return zone;
}

// Una sala abierta de 10x10, sin paredes.
Zone open_cave() { return Zone(ZoneKind::CAVE, 10, 10); }

// Una mina con `levels` salas de 10x10.
Mine mine_with_levels(const int levels) {
    Mine mine(GameConfig{}.cave());
    for (int i = 0; i < levels; ++i) {
        mine.add_room(10, 10);
    }
    return mine;
}

// Un jugador de prueba en esa posición de la caverna.
Player player_at(const WorldPosition position) {
    return Player(GameConfig{}.player, 1, position, ZoneId{ZoneKind::CAVE, 0}, 0);
}

}  // namespace

// --- Rocas ---

// Las rocas que quedan en la sala, con su tipo; al picarla entera, desaparece.
TEST(MineRoomTest, ListsTheRocks) {
    MineRoom room(5, 5);
    room.place_mineral_rock(1, 2, std::make_unique<CoalRock>());
    room.place_mineral_rock(3, 4, std::make_unique<GoldRock>());

    const std::vector<RockTile> rocks = room.get_rocks();
    ASSERT_EQ(rocks.size(), 2u);
    EXPECT_EQ(rocks[0].x, 1);
    EXPECT_EQ(rocks[0].y, 2);
    EXPECT_EQ(rocks[0].type, MineralType::COAL);
    EXPECT_EQ(rocks[1].type, MineralType::GOLD);

    std::mt19937 generator(1);
    ItemInventory inventory(9);
    room.mine_rock(1, 2, 10000, generator, inventory);
    EXPECT_EQ(room.get_rocks().size(), 1u);
}

// --- Cofres ---

TEST(MineChestTest, KnowsIfItWasOpened) {
    MineChest chest(WorldPosition{1.5, 1.5}, 20);
    EXPECT_FALSE(chest.was_opened());
    EXPECT_EQ(chest.collect_gold_coins(), 20);
    EXPECT_TRUE(chest.was_opened());
}

// --- Enemigos ---

// Cada enemigo de la sala tiene un id distinto, y se listan todos con su tipo.
TEST(MineRoomTest, EnemiesGetIdsAndAreListed) {
    MineRoom room(10, 10);
    room.add_skeleton(Skeleton(STATS, 3000, WorldPosition{1.5, 1.5}));
    room.add_orc_group(OrcGroup(1, STATS, {{2.5, 2.5}, {3.5, 2.5}, {4.5, 2.5}}));
    room.set_skull(Skull(STATS, FlameType::BLUE, 2.0, WorldPosition{8.5, 8.5}));

    const std::vector<EnemySpot> enemies = room.get_enemies();
    ASSERT_EQ(enemies.size(), 5u);
    std::set<int> ids;
    int orcs = 0;
    for (const EnemySpot& enemy: enemies) {
        ids.insert(enemy.id);
        orcs += enemy.kind == EnemyKind::ORC ? 1 : 0;
        EXPECT_TRUE(enemy.alive);
        EXPECT_GT(enemy.id, 0);  // ninguno quedó sin id (-1)
    }
    EXPECT_EQ(ids.size(), 5u);  // todos distintos
    EXPECT_EQ(orcs, 3);
}

// La pareja de vampiros se lista como una vampira y un vampiro.
TEST(MineRoomTest, VampirePairIsListedAsWomanAndMan) {
    MineRoom room(10, 10);
    room.add_vampire_pair(VampirePair(1, STATS, WorldPosition{1.5, 1.5}, WorldPosition{2.5, 1.5}));

    const std::vector<EnemySpot> enemies = room.get_enemies();
    ASSERT_EQ(enemies.size(), 2u);
    EXPECT_EQ(enemies[0].kind, EnemyKind::VAMPIRE_WOMAN);
    EXPECT_EQ(enemies[1].kind, EnemyKind::VAMPIRE_MAN);
    EXPECT_NE(enemies[0].id, enemies[1].id);
}

TEST(MineRoomTest, OnlyOneSkullPerRoom) {
    MineRoom room(10, 10);
    room.set_skull(Skull(STATS, FlameType::BLUE, 2.0, WorldPosition{1.5, 1.5}));
    EXPECT_THROW(room.set_skull(Skull(STATS, FlameType::GREEN, 2.0, WorldPosition{2.5, 2.5})),
                 RoomAlreadyHasSkullError);
}

TEST(MineRoomTest, EnemiesOutsideTheRoomAreRejected) {
    MineRoom room(5, 5);
    EXPECT_THROW(room.add_skeleton(Skeleton(STATS, 3000, WorldPosition{7.5, 1.5})),
                 InvalidPositionError);
}

// Un golpe le saca vida; cuando muere, queda en el piso y suelta loot.
TEST(MineRoomTest, HittingAnEnemyUntilItDies) {
    MineRoom room(10, 10);
    room.add_skeleton(Skeleton(STATS, 3000, WorldPosition{2.5, 2.5}));  // 20 de vida
    std::mt19937 generator(1);

    EXPECT_TRUE(room.hit_enemy_at(2, 2, 10, generator));
    EXPECT_TRUE(room.has_living_enemy_at(2, 2));  // le quedan 10
    EXPECT_TRUE(room.hit_enemy_at(2, 2, 10, generator));
    EXPECT_FALSE(room.has_living_enemy_at(2, 2));  // murió
    EXPECT_EQ(room.get_loot_drops().size(), 1u);
    EXPECT_FALSE(room.get_enemies()[0].alive);
}

TEST(MineRoomTest, HittingAnEmptyTileHitsNothing) {
    MineRoom room(10, 10);
    std::mt19937 generator(1);
    EXPECT_FALSE(room.hit_enemy_at(3, 3, 10, generator));
}

// La calavera recibe el golpe pero no muere.
TEST(MineRoomTest, TheSkullCannotBeKilled) {
    MineRoom room(10, 10);
    room.set_skull(Skull(STATS, FlameType::BLUE, 2.0, WorldPosition{4.5, 4.5}));
    std::mt19937 generator(1);
    for (int i = 0; i < 10; ++i) {
        EXPECT_TRUE(room.hit_enemy_at(4, 4, 100, generator));
    }
    EXPECT_TRUE(room.has_living_enemy_at(4, 4));
    EXPECT_TRUE(room.get_loot_drops().empty());
}

// Si muere la vampira, el vampiro sigue vivo (y entra en frenesí).
TEST(MineRoomTest, KillingOneVampireLeavesTheOther) {
    MineRoom room(10, 10);
    room.add_vampire_pair(VampirePair(1, STATS, WorldPosition{1.5, 1.5}, WorldPosition{2.5, 1.5}));
    std::mt19937 generator(1);
    room.hit_enemy_at(1, 1, 100, generator);  // la vampira
    EXPECT_FALSE(room.has_living_enemy_at(1, 1));
    EXPECT_TRUE(room.has_living_enemy_at(2, 1));
    EXPECT_EQ(room.get_loot_drops().size(), 1u);
}

// El golpe que mata dice a quién: para el set de pelea del centro comunitario.
TEST(MineRoomTest, StrikeReportsWhoDied) {
    MineRoom room(10, 10);
    room.add_skeleton(Skeleton(STATS, 3000, WorldPosition{2.5, 2.5}));  // 20 de vida
    std::mt19937 generator(1);
    EXPECT_FALSE(room.strike_enemy_at(2, 2, 10, generator).has_value());  // sigue vivo
    const std::optional<EnemyDefeat> muerto = room.strike_enemy_at(2, 2, 10, generator);
    ASSERT_TRUE(muerto.has_value());
    EXPECT_EQ(muerto->kind, EnemyKind::SKELETON);
    EXPECT_FALSE(room.strike_enemy_at(2, 2, 10, generator).has_value());  // ya no hay nadie
}

// De un orco o un vampiro también dice su grupo o su pareja.
TEST(MineRoomTest, StrikeReportsTheGroupOrPair) {
    MineRoom room(10, 10);
    room.add_orc_group(OrcGroup(4, STATS, {{2.5, 2.5}, {3.5, 2.5}, {4.5, 2.5}}));
    room.add_vampire_pair(VampirePair(7, STATS, WorldPosition{1.5, 6.5}, WorldPosition{2.5, 6.5}));
    std::mt19937 generator(1);

    const std::optional<EnemyDefeat> orco = room.strike_enemy_at(3, 2, 100, generator);
    ASSERT_TRUE(orco.has_value());
    EXPECT_EQ(orco->kind, EnemyKind::ORC);
    EXPECT_EQ(orco->group_id, 4);

    const std::optional<EnemyDefeat> vampira = room.strike_enemy_at(1, 6, 100, generator);
    ASSERT_TRUE(vampira.has_value());
    EXPECT_EQ(vampira->kind, EnemyKind::VAMPIRE_WOMAN);
    EXPECT_EQ(vampira->group_id, 7);
}

// Un jugador cerca: el enemigo camina hacia él.
TEST(MineRoomTest, EnemiesChaseANearbyPlayer) {
    MineRoom room(10, 10);
    room.add_skeleton(Skeleton(STATS, 3000, WorldPosition{1.5, 1.5}));
    const std::vector<RoomTarget> players{{1, WorldPosition{5.5, 1.5}}};
    room.tick(100, players, open_cave());
    const WorldPosition position = room.get_enemies()[0].position;
    EXPECT_GT(position.x, 1.5);
    EXPECT_DOUBLE_EQ(position.y, 1.5);
}

// Lejos no lo ve: se queda quieto.
TEST(MineRoomTest, EnemiesIgnoreFarPlayers) {
    MineRoom room(10, 10);
    room.add_skeleton(Skeleton(STATS, 3000, WorldPosition{0.5, 0.5}));
    const std::vector<RoomTarget> players{{1, WorldPosition{9.5, 9.5}}};
    EXPECT_FALSE(room.tick(1000, players, open_cave()).changed);
    EXPECT_DOUBLE_EQ(room.get_enemies()[0].position.x, 0.5);
    EXPECT_FALSE(room.get_enemies()[0].attacking);
}

// En su alcance le pega; el siguiente golpe espera el cooldown. Mientras lo
// tiene cerca, el cliente lo anima atacando.
TEST(MineRoomTest, EnemiesHitPlayersInRange) {
    MineRoom room(10, 10);
    room.add_skeleton(Skeleton(STATS, 3000, WorldPosition{1.5, 1.5}));
    const std::vector<RoomTarget> players{{1, WorldPosition{1.5 + STATS.attack_range, 1.5}}};
    const RoomTickResult first = room.tick(10, players, open_cave());
    ASSERT_EQ(first.hits.size(), 1u);
    EXPECT_EQ(first.hits[0].player, 1);
    EXPECT_EQ(first.hits[0].damage, STATS.damage_hp);
    EXPECT_TRUE(room.get_enemies()[0].attacking);
    EXPECT_TRUE(room.tick(10, players, open_cave()).hits.empty());  // cooldown
    EXPECT_TRUE(room.get_enemies()[0].attacking);  // sigue cerca: sigue animado atacando
}

// Entrar en rango de ataque cuenta como cambio para el cliente, aunque el
// enemigo no se haya movido de baldosa ni haya muerto.
TEST(MineRoomTest, EnteringAttackRangeCountsAsChanged) {
    MineRoom room(10, 10);
    room.add_skeleton(Skeleton(STATS, 3000, WorldPosition{1.5, 1.5}));
    const std::vector<RoomTarget> players{{1, WorldPosition{1.5 + STATS.attack_range, 1.5}}};
    EXPECT_TRUE(room.tick(10, players, open_cave()).changed);
}

// Una pared en el medio: el enemigo no la atraviesa.
TEST(MineRoomTest, WallsStopEnemies) {
    Zone cave = open_cave();
    for (int16_t y = 0; y < 10; ++y) {
        cave.set_ground(3, y, GroundType::WALL);
    }
    MineRoom room(10, 10);
    room.add_skeleton(Skeleton(STATS, 3000, WorldPosition{1.5, 1.5}));
    const std::vector<RoomTarget> players{{1, WorldPosition{5.5, 1.5}}};
    for (int i = 0; i < 50; ++i) {
        room.tick(100, players, cave);
    }
    EXPECT_LT(room.get_enemies()[0].position.x, 3.0);
}

// El esqueleto muerto revive pasado su tiempo.
TEST(MineRoomTest, DeadSkeletonsComeBack) {
    MineRoom room(10, 10);
    room.add_skeleton(Skeleton(STATS, 3000, WorldPosition{1.5, 1.5}));
    std::mt19937 generator(1);
    while (room.has_living_enemy_at(1, 1)) {
        room.hit_enemy_at(1, 1, 100, generator);
    }
    EXPECT_TRUE(room.tick(3000, {}, open_cave()).changed);
    EXPECT_TRUE(room.has_living_enemy_at(1, 1));
}

// La calavera le dispara al jugador que tiene a su alcance.
TEST(MineRoomTest, SkullShootsAtANearbyPlayer) {
    MineRoom room(10, 10);
    room.set_skull(Skull(SKULL_STATS, FlameType::BLUE, 2.0, WorldPosition{1.5, 1.5}));
    const std::vector<RoomTarget> players{{1, WorldPosition{5.5, 1.5}}};
    room.tick(10, players, open_cave());
    EXPECT_EQ(room.get_flames().size(), 1u);
    room.tick(10, players, open_cave());
    EXPECT_EQ(room.get_flames().size(), 1u);  // cooldown: no vuelve a disparar enseguida
}

// La llama avanza, lastima al que toca y se apaga.
TEST(MineRoomTest, FlamesHurtWhoTheyTouch) {
    MineRoom room(10, 10);
    Player player = player_at(WorldPosition{4.5, 1.5});
    const int initial_health = player.get_health();
    room.add_flame(Flame(FlameType::BLUE, 1.5, 1.5, 1.0, 0.0, 4.0, 5));
    std::set<PlayerId> hurt;
    for (int i = 0; i < 20 && hurt.empty(); ++i) {
        hurt = room.tick_hazards(100, {&player}, open_cave());
    }
    EXPECT_EQ(hurt.count(1), 1u);
    EXPECT_EQ(player.get_health(), initial_health - 5);
    EXPECT_TRUE(room.get_flames().empty());
}

// Contra una pared, la llama se apaga.
TEST(MineRoomTest, FlamesStopAtWalls) {
    Zone cave = open_cave();
    for (int16_t y = 0; y < 10; ++y) {
        cave.set_ground(3, y, GroundType::WALL);
    }
    MineRoom room(10, 10);
    room.add_flame(Flame(FlameType::BLUE, 1.5, 1.5, 1.0, 0.0, 4.0, 5));
    for (int i = 0; i < 10; ++i) {
        room.tick_hazards(100, {}, cave);
    }
    EXPECT_TRUE(room.get_flames().empty());
}

// Los pinches activos lastiman al que está parado encima.
TEST(MineRoomTest, SpikesHurtWhoStandsOnThem) {
    MineRoom room(10, 10);
    room.add_spike_trap(SpikeTrap(WorldPosition{2.5, 2.5}, 1000, 1000, 7));
    Player player = player_at(WorldPosition{2.5, 2.5});
    const int initial_health = player.get_health();
    for (int i = 0; i < 25; ++i) {
        room.tick_hazards(100, {&player}, open_cave());
    }
    EXPECT_LT(player.get_health(), initial_health);
}

// El lanzallamas, desde la pared, dispara hacia la sala.
TEST(MineRoomTest, FlamethrowerShootsIntoTheRoom) {
    Zone cave = open_cave();
    cave.set_ground(0, 5, GroundType::WALL);
    MineRoom room(10, 10);
    room.add_flamethrower(FlamethrowerTrap(WorldPosition{0.5, 5.5}, 10, 5000,
                                           FlamethrowerStats{1.0, 0.0, 4.0, 5, 500}));
    for (int i = 0; i < 5; ++i) {
        room.tick_hazards(20, {}, cave);
    }
    ASSERT_FALSE(room.get_flames().empty());
    EXPECT_GE(room.get_flames()[0].get_position().x, 1.0);  // ya salió de la pared
}

// Con sangre cerca, el vampiro muerto revive a los pocos segundos.
TEST(MineRoomTest, BloodNearbyRevivesADeadVampire) {
    MineRoom room(10, 10);
    room.add_vampire_pair(VampirePair(1, STATS, WorldPosition{1.5, 1.5}, WorldPosition{6.5, 1.5}));
    std::mt19937 generator(1);
    room.hit_enemy_at(1, 1, 100, generator);  // muere la vampira
    ASSERT_FALSE(room.has_living_enemy_at(1, 1));

    room.notify_blood(WorldPosition{2.5, 1.5});  // a una baldosa
    EXPECT_TRUE(room.tick(3000, {}, open_cave()).changed);
    EXPECT_TRUE(room.has_living_enemy_at(1, 1));
}

// Sangre lejos, o sin sangre: el vampiro sigue muerto.
TEST(MineRoomTest, BloodFarAwayDoesNothing) {
    MineRoom room(10, 10);
    room.add_vampire_pair(VampirePair(1, STATS, WorldPosition{1.5, 1.5}, WorldPosition{6.5, 1.5}));
    std::mt19937 generator(1);
    room.hit_enemy_at(1, 1, 100, generator);
    room.notify_blood(WorldPosition{8.5, 8.5});
    room.tick(5000, {}, open_cave());
    EXPECT_FALSE(room.has_living_enemy_at(1, 1));
}

// La sangre queda en el piso y se seca a los 3 segundos.
TEST(MineRoomTest, BloodStainDriesAfterAWhile) {
    MineRoom room(10, 10);
    room.notify_blood(WorldPosition{2.5, 1.5});
    ASSERT_EQ(room.get_blood_stains().size(), 1u);
    room.tick_blood(BLOOD_DURATION_MS - 1);
    EXPECT_EQ(room.get_blood_stains().size(), 1u);  // todavía no se secó
    room.tick_blood(1);
    EXPECT_TRUE(room.get_blood_stains().empty());
}

// Al volver a poblar la sala, la sangre de la visita anterior desaparece.
TEST(MineRoomTest, ClearingTheRoomRemovesTheBlood) {
    MineRoom room(10, 10);
    room.notify_blood(WorldPosition{2.5, 1.5});
    room.clear_creatures();
    EXPECT_TRUE(room.get_blood_stains().empty());
}

// --- Aparición ---

// En el nivel 1 no hay calavera: el único spawn tiene un enemigo común.
TEST(MineTest, FirstLevelHasNoSkull) {
    Mine mine = mine_with_levels(1);
    std::mt19937 generator(7);
    mine.populate_level(1, cave_with_spawns({{5, 5}}), generator);
    const auto enemies = mine.get_room(1).get_enemies();
    ASSERT_FALSE(enemies.empty());
    for (const EnemySpot& enemy: enemies) {
        EXPECT_NE(enemy.kind, EnemyKind::SKULL);
    }
}

// En los primeros niveles no hay vampiros (probado con muchas tiradas).
TEST(MineTest, NoVampiresInTheFirstLevels) {
    Mine mine = mine_with_levels(1);
    for (unsigned seed = 0; seed < 50; ++seed) {
        std::mt19937 generator(seed);
        mine.populate_level(1, cave_with_spawns({{5, 5}}), generator);
        for (const EnemySpot& enemy: mine.get_room(1).get_enemies()) {
            EXPECT_NE(enemy.kind, EnemyKind::VAMPIRE_MAN) << "semilla " << seed;
            EXPECT_NE(enemy.kind, EnemyKind::VAMPIRE_WOMAN) << "semilla " << seed;
        }
    }
}

// Desde el nivel 2 hay exactamente una calavera, aunque haya varios spawns.
TEST(MineTest, OneSkullFromTheSecondLevel) {
    Mine mine = mine_with_levels(2);
    std::mt19937 generator(3);
    mine.populate_level(2, cave_with_spawns({{2, 2}, {7, 7}}), generator);
    const auto enemies = mine.get_room(2).get_enemies();
    EXPECT_EQ(std::count_if(enemies.begin(), enemies.end(),
                            [](const EnemySpot& e) { return e.kind == EnemyKind::SKULL; }),
              1);
}

// Dos enemigos nunca aparecen en la misma baldosa.
TEST(MineTest, EnemiesDoNotShareTiles) {
    Mine mine = mine_with_levels(1);
    for (unsigned seed = 0; seed < 20; ++seed) {
        std::mt19937 generator(seed);
        mine.populate_level(1, cave_with_spawns({{4, 4}, {5, 5}}), generator);
        std::set<std::pair<double, double>> tiles;
        for (const EnemySpot& enemy: mine.get_room(1).get_enemies()) {
            EXPECT_TRUE(tiles.insert({enemy.position.x, enemy.position.y}).second)
                    << "semilla " << seed;
        }
    }
}

// Volver a poblar reemplaza a los enemigos (no se acumulan) y les da ids nuevos.
TEST(MineTest, RepopulatingReplacesTheEnemies) {
    Mine mine = mine_with_levels(1);
    std::mt19937 generator(1);
    const Zone zone = cave_with_spawns({{5, 5}});
    mine.populate_level(1, zone, generator);
    const auto before = mine.get_room(1).get_enemies();
    mine.populate_level(1, zone, generator);
    const auto after = mine.get_room(1).get_enemies();

    ASSERT_FALSE(after.empty());
    EXPECT_LE(after.size(), static_cast<size_t>(6));  // un solo spawn: como mucho 6 orcos
    int max_id_before = 0;
    for (const EnemySpot& enemy: before) {
        max_id_before = std::max(max_id_before, enemy.id);
    }
    for (const EnemySpot& enemy: after) {
        EXPECT_GT(enemy.id, max_id_before);
    }
}

TEST(MineTest, TrapsComeFromTheMap) {
    Mine mine = mine_with_levels(1);
    Zone zone(ZoneKind::CAVE, 10, 10);
    zone.add_object({ObjectType::SPIKES, 2, 2});
    zone.set_ground(0, 5, GroundType::WALL);  // el lanzallamas va en la pared
    zone.add_object({ObjectType::FLAMETHROWER, 0, 5});
    mine.place_traps(1, zone);
    EXPECT_EQ(mine.get_room(1).get_spike_traps().size(), 1u);
    EXPECT_EQ(mine.get_room(1).get_flamethrowers().size(), 1u);
    EXPECT_EQ(mine.get_room(1).get_flamethrowers()[0].get_position().x, 0.5);
}

// La manada aparece alrededor de la roca: de 3 a 6 orcos, todos cerca.
TEST(MineTest, OrcPackAppearsAroundTheRock) {
    Mine mine = mine_with_levels(1);
    std::mt19937 generator(1);
    ASSERT_TRUE(mine.spawn_orc_pack(1, open_cave(), 5, 5, generator, {}));
    const auto enemies = mine.get_room(1).get_enemies();
    EXPECT_GE(enemies.size(), 3u);
    EXPECT_LE(enemies.size(), 6u);
    for (const EnemySpot& enemy: enemies) {
        EXPECT_EQ(enemy.kind, EnemyKind::ORC);
        EXPECT_LE(std::abs(enemy.position.x - 5.5), 2.0);
        EXPECT_LE(std::abs(enemy.position.y - 5.5), 2.0);
    }
}

// Ningún orco aparece en una baldosa ocupada (por ejemplo, la del jugador).
TEST(MineTest, OrcPackAvoidsTakenTiles) {
    Mine mine = mine_with_levels(1);
    for (unsigned seed = 0; seed < 20; ++seed) {
        std::mt19937 generator(seed);
        mine.get_room(1).clear_creatures();
        mine.spawn_orc_pack(1, open_cave(), 5, 5, generator, {{5, 6}});
        for (const EnemySpot& enemy: mine.get_room(1).get_enemies()) {
            EXPECT_FALSE(enemy.position.x == 5.5 && enemy.position.y == 6.5) << "semilla " << seed;
        }
    }
}

// Encerrada entre paredes, no hay lugar para una manada.
TEST(MineTest, NoRoomNoOrcPack) {
    Mine mine = mine_with_levels(1);
    Zone cave = open_cave();
    for (int16_t y = 0; y < 10; ++y) {
        for (int16_t x = 0; x < 10; ++x) {
            if (x != 5 || y != 5) {
                cave.set_ground(x, y, GroundType::WALL);
            }
        }
    }
    std::mt19937 generator(1);
    EXPECT_FALSE(mine.spawn_orc_pack(1, cave, 5, 5, generator, {}));
    EXPECT_TRUE(mine.get_room(1).get_enemies().empty());
}

// Como mucho un cofre por nivel, nunca en la entrada, la escalera ni al lado;
// y con muchas tiradas, alguna vez aparece.
TEST(MineTest, AbandonedChestsAppearAwayFromTheExits) {
    Mine mine = mine_with_levels(1);
    Zone cave = open_cave();
    cave.add_object({ObjectType::CAVE_EXIT, 9, 9});
    cave.add_object({ObjectType::STAIRS, 0, 0});
    int with_chest = 0;
    for (unsigned seed = 0; seed < 50; ++seed) {
        std::mt19937 generator(seed);
        mine.populate_level(1, cave, generator);
        const auto& chests = mine.get_room(1).get_chests();
        ASSERT_LE(chests.size(), 1u) << "semilla " << seed;
        for (const MineChest& chest: chests) {
            const WorldPosition p = chest.get_position();
            EXPECT_FALSE(p.x >= 8.0 && p.y >= 8.0) << "al lado de la salida, semilla " << seed;
            EXPECT_FALSE(p.x < 2.0 && p.y < 2.0) << "al lado de la escalera, semilla " << seed;
            EXPECT_FALSE(chest.was_opened());
            ++with_chest;
        }
    }
    EXPECT_GT(with_chest, 0);
}
