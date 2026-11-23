#include <memory>
#include <random>
#include <set>
#include <vector>

#include <gtest/gtest.h>

#include "server/game_logic/enemies/orc_group.h"
#include "server/game_logic/enemies/skeleton.h"
#include "server/game_logic/enemies/skull.h"
#include "server/game_logic/enemies/vampire_pair.h"
#include "server/game_logic/inventory/item_inventory.h"
#include "server/game_logic/mining/coal_rock.h"
#include "server/game_logic/mining/gold_rock.h"
#include "server/game_logic/mining/mine_chest.h"
#include "server/game_logic/mining/mine_room.h"
#include "server/server_error.h"

namespace {

// daño, vida, velocidad, rango de ataque, intervalo entre ataques (ms)
const EnemyStats STATS{5, 20, 1.0, 1.0, 1000};

}  // namespace

// --- Rocas ---

// Las rocas que quedan en la sala, con su tipo; al picarla entera, desaparece.
TEST(MineRoomTest, ListsTheRocks) {
    MineRoom room(5, 5);
    room.place_mineral_rock(1, 2, std::make_unique<CoalRock>());
    room.place_mineral_rock(3, 4, std::make_unique<GoldRock>());

    const std::vector<RockTile> rocas = room.get_rocks();
    ASSERT_EQ(rocas.size(), 2u);
    EXPECT_EQ(rocas[0].x, 1);
    EXPECT_EQ(rocas[0].y, 2);
    EXPECT_EQ(rocas[0].type, MineralType::COAL);
    EXPECT_EQ(rocas[1].type, MineralType::GOLD);

    std::mt19937 gen(1);
    ItemInventory inventario(9);
    room.mine_rock(1, 2, 10000, gen, inventario);
    EXPECT_EQ(room.get_rocks().size(), 1u);
}

// --- Cofres ---

TEST(MineChestTest, KnowsIfItWasOpened) {
    MineChest cofre(WorldPosition{1.5, 1.5}, 20);
    EXPECT_FALSE(cofre.was_opened());
    EXPECT_EQ(cofre.collect_gold_coins(), 20);
    EXPECT_TRUE(cofre.was_opened());
}

// --- Enemigos ---

// Cada enemigo de la sala tiene un id distinto, y se listan todos con su tipo.
TEST(MineRoomTest, EnemiesGetIdsAndAreListed) {
    MineRoom room(10, 10);
    room.add_skeleton(Skeleton(STATS, 3000, WorldPosition{1.5, 1.5}));
    room.add_orc_group(OrcGroup(1, STATS, {{2.5, 2.5}, {3.5, 2.5}, {4.5, 2.5}}));
    room.set_skull(Skull(STATS, FlameType::BLUE, 2.0, WorldPosition{8.5, 8.5}));

    const std::vector<EnemySpot> enemigos = room.get_enemies();
    ASSERT_EQ(enemigos.size(), 5u);
    std::set<int> ids;
    int orcos = 0;
    for (const EnemySpot& enemigo: enemigos) {
        ids.insert(enemigo.id);
        orcos += enemigo.kind == EnemyKind::ORC ? 1 : 0;
        EXPECT_TRUE(enemigo.alive);
        EXPECT_GT(enemigo.id, 0);  // ninguno quedó sin id (-1)
    }
    EXPECT_EQ(ids.size(), 5u);  // todos distintos
    EXPECT_EQ(orcos, 3);
}

// La pareja de vampiros se lista como una vampira y un vampiro.
TEST(MineRoomTest, VampirePairIsListedAsWomanAndMan) {
    MineRoom room(10, 10);
    room.add_vampire_pair(VampirePair(1, STATS, WorldPosition{1.5, 1.5}, WorldPosition{2.5, 1.5}));

    const std::vector<EnemySpot> enemigos = room.get_enemies();
    ASSERT_EQ(enemigos.size(), 2u);
    EXPECT_EQ(enemigos[0].kind, EnemyKind::VAMPIRE_WOMAN);
    EXPECT_EQ(enemigos[1].kind, EnemyKind::VAMPIRE_MAN);
    EXPECT_NE(enemigos[0].id, enemigos[1].id);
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