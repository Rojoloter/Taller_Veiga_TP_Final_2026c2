#include "server/action_handler.h"

#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "tests/test_maps.h"

namespace {

constexpr uint8_t WATERING_CAN_SLOT = 1;
constexpr uint8_t SHOVEL_SLOT = 2;
constexpr uint8_t PICKAXE_SLOT = 0;

struct TwoPlayerGame {
    Game game{"test", 2, test_map()};
    ActionHandler actions{game};
    TwoPlayerGame() { game.add_player(1); }
};

struct OnePlayerGame {
    Game game{"test", 1, test_map()};
    ActionHandler actions{game};
    OnePlayerGame() { game.add_player(1); }
};

}  // namespace

TEST(ActionHandlerTest, ShovelTillsGrassNextToThePlayer) {
    OnePlayerGame g;
    const Position target{SPAWN_X + 1, SPAWN_Y};

    const std::vector<TargetedEvent> events = g.actions.use_item(1, {SHOVEL_SLOT, target});

    ASSERT_EQ(events.size(), 1u);
    EXPECT_FALSE(events[0].recipient.has_value());  // la tierra la ven todos
    const auto* soil = std::get_if<SoilUpdatedEvent>(&events[0].event);
    ASSERT_NE(soil, nullptr);
    EXPECT_EQ(soil->pos.x, target.x);
    EXPECT_TRUE(soil->treated);
    EXPECT_TRUE(g.game.get_farm().is_soil_treated(target.x, target.y));
}

TEST(ActionHandlerTest, CannotTillTwice) {
    OnePlayerGame g;
    const Position target{SPAWN_X + 1, SPAWN_Y};
    g.actions.use_item(1, {SHOVEL_SLOT, target});
    EXPECT_TRUE(g.actions.use_item(1, {SHOVEL_SLOT, target}).empty());
}

TEST(ActionHandlerTest, CannotReachFarTiles) {
    OnePlayerGame g;
    const Position far{SPAWN_X + 2, SPAWN_Y};
    EXPECT_TRUE(g.actions.use_item(1, {SHOVEL_SLOT, far}).empty());
    EXPECT_FALSE(g.game.get_farm().is_soil_treated(far.x, far.y));
}

TEST(ActionHandlerTest, CannotTillUnderObjects) {
    OnePlayerGame g;
    const Position cabin{SPAWN_X, SPAWN_Y - 1};
    EXPECT_TRUE(g.actions.use_item(1, {SHOVEL_SLOT, cabin}).empty());
}

TEST(ActionHandlerTest, WateringWithoutCropDoesNothing) {
    OnePlayerGame g;
    const Position target{SPAWN_X + 1, SPAWN_Y};
    g.actions.use_item(1, {SHOVEL_SLOT, target});
    EXPECT_TRUE(g.actions.use_item(1, {WATERING_CAN_SLOT, target}).empty());
}

TEST(ActionHandlerTest, PickaxeDoesNothingInTheFarm) {
    OnePlayerGame g;
    EXPECT_TRUE(g.actions.use_item(1, {PICKAXE_SLOT, {SPAWN_X + 1, SPAWN_Y}}).empty());
}

// Un jugador que entra después recibe la tierra que ya araron los demás.
TEST(ActionHandlerTest, SnapshotHasTheTilledSoil) {
    TwoPlayerGame g;
    const Position arada{SPAWN_X + 1, SPAWN_Y};
    g.actions.use_item(1, {SHOVEL_SLOT, arada});

    g.game.add_player(2);
    const std::vector<TargetedEvent> eventos = g.actions.farm_soil_snapshot(2);

    ASSERT_EQ(eventos.size(), 1u);
    EXPECT_EQ(eventos[0].recipient, std::optional<PlayerId>(2));  // solo al que entra
    const auto* soil = std::get_if<SoilUpdatedEvent>(&eventos[0].event);
    ASSERT_NE(soil, nullptr);
    EXPECT_EQ(soil->pos.x, arada.x);
    EXPECT_EQ(soil->pos.y, arada.y);
    EXPECT_TRUE(soil->treated);
}

TEST(ActionHandlerTest, SnapshotOfAnUntouchedFarmIsEmpty) {
    OnePlayerGame g;
    EXPECT_TRUE(g.actions.farm_soil_snapshot(1).empty());
}
