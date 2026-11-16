#include "client/game_state.h"

#include <gtest/gtest.h>

namespace {

constexpr PlayerId YO = 1;
constexpr PlayerId OTRO = 2;
const ZoneId GRANJA{ZoneKind::FARM};
const ZoneId PUEBLO{ZoneKind::TOWN};

}  // namespace

TEST(GameState, PlayersInMyZoneAreVisible) {
    GameState partida(YO);
    partida.update(PlayerJoinedEvent{YO, Position{1, 1}, GRANJA, 0});
    partida.update(PlayerJoinedEvent{OTRO, Position{2, 2}, GRANJA, 0});

    EXPECT_TRUE(partida.is_in_my_zone(YO));
    EXPECT_TRUE(partida.is_in_my_zone(OTRO));
}

// La posición de un jugador en otra zona no es de mi mapa: no se dibuja.
TEST(GameState, PlayersInAnotherZoneAreNotVisible) {
    GameState partida(YO);
    partida.update(PlayerJoinedEvent{YO, Position{1, 1}, GRANJA, 0});
    partida.update(PlayerJoinedEvent{OTRO, Position{2, 2}, GRANJA, 0});

    partida.update(PlayerMovedEvent{OTRO, Position{29, 14}, PUEBLO});
    EXPECT_FALSE(partida.is_in_my_zone(OTRO));

    // Si yo también voy al pueblo, lo vuelvo a ver.
    partida.update(PlayerMovedEvent{YO, Position{29, 14}, PUEBLO});
    EXPECT_TRUE(partida.is_in_my_zone(OTRO));
}

// Dos niveles de la caverna son zonas distintas.
TEST(GameState, CaveLevelsAreDifferentZones) {
    GameState partida(YO);
    partida.update(PlayerJoinedEvent{YO, Position{1, 1}, ZoneId{ZoneKind::CAVE, 0}, 0});
    partida.update(PlayerJoinedEvent{OTRO, Position{1, 1}, ZoneId{ZoneKind::CAVE, 1}, 0});

    EXPECT_FALSE(partida.is_in_my_zone(OTRO));
}

// Mientras no llegó mi posición no sé en qué zona estoy: no se dibuja a nadie.
TEST(GameState, NobodyIsVisibleUntilIKnowMyZone) {
    GameState partida(YO);
    partida.update(PlayerJoinedEvent{OTRO, Position{2, 2}, GRANJA, 0});

    EXPECT_FALSE(partida.is_in_my_zone(OTRO));
}

TEST(GameState, PlayerThatLeftIsNotVisible) {
    GameState partida(YO);
    partida.update(PlayerJoinedEvent{YO, Position{1, 1}, GRANJA, 0});
    partida.update(PlayerJoinedEvent{OTRO, Position{2, 2}, GRANJA, 0});

    partida.update(PlayerLeftEvent{OTRO});
    EXPECT_FALSE(partida.is_in_my_zone(OTRO));
    EXPECT_EQ(partida.get_players().count(OTRO), 0u);
}
