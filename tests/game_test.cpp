#include "server/game_logic/game.h"

#include <gtest/gtest.h>

#include "server/server_error.h"

namespace {

// Tamaño de la granja: estos tests solo prueban jugadores, alcanza con una chica.
constexpr int FARM_SIZE = 10;

}  // namespace

TEST(GameTest, AddedPlayersHaveTheirInitialPosition) {
    Game game("test", 2, FARM_SIZE, FARM_SIZE);
    game.add_player(1, Position{0, 0});
    game.add_player(2, Position{5, 5});

    auto positions = game.get_players_positions();

    ASSERT_EQ(positions.size(), 2u);
    EXPECT_EQ(positions.at(1).x, 0);
    EXPECT_EQ(positions.at(1).y, 0);
    EXPECT_EQ(positions.at(2).x, 5);
    EXPECT_EQ(positions.at(2).y, 5);
}

TEST(GameTest, MovingOnePlayerDoesNotMoveTheOther) {
    Game game("test", 2, FARM_SIZE, FARM_SIZE);
    game.add_player(1, Position{0, 0});
    game.add_player(2, Position{5, 5});

    game.move_player(1, Direction::RIGHT);
    game.move_player(1, Direction::DOWN);

    auto positions = game.get_players_positions();

    EXPECT_EQ(positions.at(1).x, 1);
    EXPECT_EQ(positions.at(1).y, 1);
    EXPECT_EQ(positions.at(2).x, 5);
    EXPECT_EQ(positions.at(2).y, 5);
}

TEST(GameTest, CannotExceedMaxPlayers) {
    Game game("test", 2, FARM_SIZE, FARM_SIZE);
    game.add_player(1, Position{0, 0});
    game.add_player(2, Position{1, 1});

    EXPECT_THROW(game.add_player(3, Position{2, 2}), GameFullError);

    auto positions = game.get_players_positions();
    EXPECT_EQ(positions.size(), 2u);
    EXPECT_EQ(positions.count(3), 0u);
}
