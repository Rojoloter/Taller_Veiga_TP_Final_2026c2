#include "client/game/game_state.h"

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

// --- Fin del día ---

TEST(GameState, DayEndedWaitsForMyOk) {
    GameState partida(YO);
    partida.update(DayEndedEvent{3, DayEndReason::ALL_UNCONSCIOUS});

    EXPECT_TRUE(partida.is_waiting_ok());
    EXPECT_EQ(partida.get_day(), 3);
    EXPECT_EQ(partida.get_day_end_reason(), DayEndReason::ALL_UNCONSCIOUS);
    EXPECT_FALSE(partida.has_confirmed_ok());
}

// El Ok se le manda al server una sola vez, aunque se aprete varias veces.
TEST(GameState, OkIsConfirmedOnlyOnce) {
    GameState partida(YO);
    partida.update(DayEndedEvent{3, DayEndReason::CLOCK});

    EXPECT_TRUE(partida.confirm_ok());
    EXPECT_TRUE(partida.has_confirmed_ok());
    EXPECT_FALSE(partida.confirm_ok());
}

// Antes de que termine el día no hay Ok que dar.
TEST(GameState, NoOkWhileTheDayIsRunning) {
    GameState partida(YO);
    EXPECT_FALSE(partida.confirm_ok());
}

// Con el día nuevo se cierra el cartel, y el próximo fin de día pide otro Ok.
TEST(GameState, NewDayClosesTheDayEnd) {
    GameState partida(YO);
    partida.update(DayEndedEvent{3, DayEndReason::CLOCK});
    partida.confirm_ok();

    partida.update(NewDayEvent{4});
    EXPECT_FALSE(partida.is_waiting_ok());
    EXPECT_EQ(partida.get_day(), 4);
    EXPECT_EQ(partida.get_minute_of_day(), 0);

    partida.update(DayEndedEvent{4, DayEndReason::CLOCK});
    EXPECT_TRUE(partida.confirm_ok());
}

// --- Inconsciente ---

// Sin vida o sin energía, mi jugador queda inconsciente (la misma regla que el server).
TEST(GameState, UnconsciousWithoutHealthOrEnergy) {
    GameState partida(YO);
    partida.update(PlayerStatusEvent{100, 100, 50, 100});
    EXPECT_FALSE(partida.am_i_unconscious());

    partida.update(PlayerStatusEvent{100, 100, 0, 100});
    EXPECT_TRUE(partida.am_i_unconscious());

    partida.update(PlayerStatusEvent{0, 100, 80, 100});
    EXPECT_TRUE(partida.am_i_unconscious());
}

// Antes de que llegue mi estado (todo en 0) no estoy inconsciente.
TEST(GameState, NotUnconsciousBeforeTheStatusArrives) {
    const GameState partida(YO);
    EXPECT_FALSE(partida.am_i_unconscious());
}

// Al día siguiente el server me recupera y vuelvo a estar bien.
TEST(GameState, RecoversWithTheNextStatus) {
    GameState partida(YO);
    partida.update(PlayerStatusEvent{100, 100, 0, 100});
    partida.update(PlayerStatusEvent{100, 100, 50, 100});
    EXPECT_FALSE(partida.am_i_unconscious());
}

// --- Mapa general ---

// El mapa general necesita saber en qué zona está cada jugador.
TEST(GameState, KnowsTheZoneOfEachPlayer) {
    GameState partida(YO);
    partida.update(PlayerJoinedEvent{OTRO, Position{2, 2}, ZoneId{ZoneKind::CAVE, 3}, 0});
    EXPECT_EQ(partida.get_player_zone(OTRO), (ZoneId{ZoneKind::CAVE, 3}));
    EXPECT_EQ(partida.get_player_zone(YO), std::nullopt);
}

TEST(GameState, KeepsTheWorldMap) {
    GameState partida(YO);
    EXPECT_FALSE(partida.get_world_map().has_value());
    partida.update(WorldMapEvent{Zone(ZoneKind::FARM, 4, 4), Zone(ZoneKind::TOWN, 6, 6)});
    ASSERT_TRUE(partida.get_world_map().has_value());
    EXPECT_EQ(partida.get_world_map()->town.get_width(), 6);
}
