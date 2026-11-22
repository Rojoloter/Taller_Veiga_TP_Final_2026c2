#include <memory>
#include <random>
#include <vector>

#include <gtest/gtest.h>

#include "server/game_logic/inventory/item_inventory.h"
#include "server/game_logic/mining/coal_rock.h"
#include "server/game_logic/mining/gold_rock.h"
#include "server/game_logic/mining/mine_chest.h"
#include "server/game_logic/mining/mine_room.h"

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

TEST(MineChestTest, KnowsIfItWasOpened) {
    MineChest cofre(WorldPosition{1.5, 1.5}, 20);
    EXPECT_FALSE(cofre.was_opened());
    EXPECT_EQ(cofre.collect_gold_coins(), 20);
    EXPECT_TRUE(cofre.was_opened());
}
