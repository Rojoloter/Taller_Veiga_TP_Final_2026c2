#include "server/game_logic/game.h"

#include <utility>

#include <gtest/gtest.h>

#include "server/server_error.h"
#include "tests/test_maps.h"

// --- Entrar a la partida ---

TEST(GameTest, PlayersSpawnBelowTheCabinDoor) {
    Game game("test", 2, test_map());
    const Position spawn = game.add_player(1);
    EXPECT_EQ(spawn.x, SPAWN_X);
    EXPECT_EQ(spawn.y, SPAWN_Y);
    game.add_player(2);

    auto positions = game.get_players_positions();
    ASSERT_EQ(positions.size(), 2u);
    EXPECT_EQ(positions.at(1).x, SPAWN_X);
    EXPECT_EQ(positions.at(1).y, SPAWN_Y);
    EXPECT_EQ(positions.at(2).x, SPAWN_X);
    EXPECT_EQ(positions.at(2).y, SPAWN_Y);
}

TEST(GameTest, PlayersStartInTheFarm) {
    Game game("test", 2, test_map());
    game.add_player(1);
    EXPECT_EQ(game.get_player_zone(1).get_kind(), ZoneKind::FARM);
}

TEST(GameTest, CannotExceedMaxPlayers) {
    Game game("test", 2, test_map());
    game.add_player(1);
    game.add_player(2);

    EXPECT_THROW(game.add_player(3), GameFullError);

    auto positions = game.get_players_positions();
    EXPECT_EQ(positions.size(), 2u);
    EXPECT_EQ(positions.count(3), 0u);
}

// --- Movimiento ---

TEST(GameTest, MovingOnePlayerDoesNotMoveTheOther) {
    Game game("test", 2, test_map());
    game.add_player(1);
    game.add_player(2);

    EXPECT_TRUE(game.move_player(1, Direction::RIGHT));
    EXPECT_TRUE(game.move_player(1, Direction::DOWN));

    auto positions = game.get_players_positions();
    EXPECT_EQ(positions.at(1).x, SPAWN_X + 1);
    EXPECT_EQ(positions.at(1).y, SPAWN_Y + 1);
    EXPECT_EQ(positions.at(2).x, SPAWN_X);
    EXPECT_EQ(positions.at(2).y, SPAWN_Y);
}

TEST(GameTest, CannotWalkIntoObjects) {
    Game game("test", 1, test_map());
    game.add_player(1);

    EXPECT_FALSE(game.move_player(1, Direction::UP));  // arriba está la cabaña
    EXPECT_EQ(game.get_players_positions().at(1).y, SPAWN_Y);
}

TEST(GameTest, CannotWalkOnWater) {
    Map map = test_map();
    map.farm.set_ground(SPAWN_X + 1, SPAWN_Y, GroundType::WATER);
    Game game("test", 1, std::move(map));
    game.add_player(1);

    EXPECT_FALSE(game.move_player(1, Direction::RIGHT));
    EXPECT_EQ(game.get_players_positions().at(1).x, SPAWN_X);
}

TEST(GameTest, CannotLeaveTheZone) {
    Game game("test", 1, test_map());
    game.add_player(1);
    EXPECT_TRUE(game.move_player(1, Direction::DOWN));  // y = 8
    EXPECT_TRUE(game.move_player(1, Direction::DOWN));  // y = 9, el borde

    EXPECT_FALSE(game.move_player(1, Direction::DOWN));
    EXPECT_EQ(game.get_players_positions().at(1).y, 9);
}
