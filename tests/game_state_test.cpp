#include "client/game/game_state.h"

#include <string>

#include <gtest/gtest.h>

#include "client/hud/game_clock.h"
#include "common/game/mineral_type.h"
#include "common/map/map.h"
#include "common/messages/mine_events.h"
#include "common/messages/player_events.h"
#include "common/messages/types.h"
#include "common/messages/world_events.h"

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

// El server avisa quién se desmaya (PLAYER_CONDITION), también de mí.
TEST(GameState, UnconsciousWhenTheServerSaysSo) {
    GameState partida(YO);
    partida.update(PlayerJoinedEvent{YO, Position{1, 1}, GRANJA, 0});
    partida.update(PlayerJoinedEvent{OTRO, Position{2, 2}, GRANJA, 0});
    EXPECT_FALSE(partida.am_i_unconscious());

    partida.update(PlayerConditionEvent{OTRO, PlayerCondition::UNCONSCIOUS});
    EXPECT_TRUE(partida.is_unconscious(OTRO));
    EXPECT_FALSE(partida.am_i_unconscious());

    partida.update(PlayerConditionEvent{YO, PlayerCondition::UNCONSCIOUS});
    EXPECT_TRUE(partida.am_i_unconscious());
}

// La vida y la energía no deciden: eso es del server.
TEST(GameState, StatusAloneDoesNotMakeMeUnconscious) {
    GameState partida(YO);
    partida.update(PlayerStatusEvent{100, 100, 0, 100});
    EXPECT_FALSE(partida.am_i_unconscious());
}

// Agotado camina más lento, pero no está desmayado.
TEST(GameState, KnowsWhoIsExhausted) {
    GameState partida(YO);
    EXPECT_EQ(partida.get_condition(OTRO), PlayerCondition::AWAKE);  // No lo conozco.
    partida.update(PlayerConditionEvent{OTRO, PlayerCondition::EXHAUSTED});
    EXPECT_EQ(partida.get_condition(OTRO), PlayerCondition::EXHAUSTED);
    EXPECT_FALSE(partida.is_unconscious(OTRO));
}

// Al día siguiente el server avisa que se recuperó.
TEST(GameState, RecoversWhenTheServerSaysSo) {
    GameState partida(YO);
    partida.update(PlayerConditionEvent{YO, PlayerCondition::UNCONSCIOUS});
    partida.update(PlayerConditionEvent{YO, PlayerCondition::AWAKE});
    EXPECT_FALSE(partida.am_i_unconscious());
}

// El que entra ve desmayado a quien ya lo estaba.
TEST(GameState, JoinedPlayersComeWithTheirCondition) {
    GameState partida(YO);
    partida.update(
            PlayerJoinedEvent{OTRO, Position{2, 2}, GRANJA, 0, PlayerCondition::UNCONSCIOUS});
    EXPECT_TRUE(partida.is_unconscious(OTRO));
    partida.update(PlayerLeftEvent{OTRO});
    EXPECT_FALSE(partida.is_unconscious(OTRO));
}

// Se animan las acciones de los demás de mi zona; la mía ya se animó al hacer click.
TEST(GameState, AnimatesOnlyOtherPlayersInMyZone) {
    GameState partida(YO);
    partida.update(PlayerJoinedEvent{YO, Position{1, 1}, GRANJA, 0});
    partida.update(PlayerJoinedEvent{OTRO, Position{2, 2}, GRANJA, 0});
    EXPECT_TRUE(partida.should_animate(PlayerActionEvent{OTRO, ItemType::SHOVEL, {3, 2}}));
    EXPECT_FALSE(partida.should_animate(PlayerActionEvent{YO, ItemType::SHOVEL, {2, 1}}));

    partida.update(PlayerMovedEvent{OTRO, Position{0, 0}, ZoneId{ZoneKind::TOWN}});
    EXPECT_FALSE(partida.should_animate(PlayerActionEvent{OTRO, ItemType::SHOVEL, {1, 0}}));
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

// --- Mina ---

// Se ven las rocas del nivel donde estoy; el server manda la lista entera cada vez.
TEST(GameState, ShowsTheRocksOfMyMineLevel) {
    GameState partida(YO);
    const ZoneId nivel_2{ZoneKind::CAVE, 1};
    partida.update(PlayerJoinedEvent{YO, Position{1, 1}, nivel_2, 0});
    partida.update(RocksEvent{
            1, {RockInfo{{3, 4}, MineralType::GOLD}, RockInfo{{5, 6}, MineralType::COAL}}});
    partida.update(RocksEvent{0, {RockInfo{{7, 7}, MineralType::SILVER}}});  // Otro nivel.
    ASSERT_EQ(partida.get_rocks_here().size(), 2u);
    EXPECT_EQ(partida.get_rocks_here()[0].mineral, MineralType::GOLD);

    // Se rompió una: llega la lista sin ella.
    partida.update(RocksEvent{1, {RockInfo{{5, 6}, MineralType::COAL}}});
    ASSERT_EQ(partida.get_rocks_here().size(), 1u);
    EXPECT_EQ(partida.get_rocks_here()[0].pos.x, 5);
}

// Fuera de la mina no hay rocas que dibujar.
TEST(GameState, NoRocksOutsideTheMine) {
    GameState partida(YO);
    partida.update(RocksEvent{0, {RockInfo{{3, 4}, MineralType::GOLD}}});
    partida.update(PlayerJoinedEvent{YO, Position{1, 1}, GRANJA, 0});
    EXPECT_TRUE(partida.get_rocks_here().empty());
}

// Debajo de la hora: en qué nivel de la mina estoy (contando desde 1).
TEST(GameState, MineLevelLabel) {
    EXPECT_EQ(game_clock::format_mine_level(ZoneId{ZoneKind::CAVE, 0}), "Mina: nivel 1");
    EXPECT_EQ(game_clock::format_mine_level(ZoneId{ZoneKind::CAVE, 9}), "Mina: nivel 10");
    EXPECT_EQ(game_clock::format_mine_level(GRANJA), "");
    EXPECT_EQ(game_clock::format_mine_level(std::nullopt), "");
}

// Se ven los enemigos del nivel donde estoy.
TEST(GameState, ShowsTheEnemiesOfMyMineLevel) {
    GameState partida(YO);
    partida.update(PlayerJoinedEvent{YO, Position{1, 1}, ZoneId{ZoneKind::CAVE, 2}, 0});
    partida.update(EnemiesEvent{2,
                                {EnemyInfo{7, EnemyType::ORC, {4, 4}, true},
                                 EnemyInfo{8, EnemyType::SKELETON, {5, 5}, false}}});
    partida.update(EnemiesEvent{0, {EnemyInfo{1, EnemyType::SKULL, {2, 2}, true}}});
    ASSERT_EQ(partida.get_enemies_here().size(), 2u);
    EXPECT_EQ(partida.get_enemies_here()[0].type, EnemyType::ORC);
    EXPECT_FALSE(partida.get_enemies_here()[1].alive);

    partida.update(PlayerMovedEvent{YO, Position{1, 1}, GRANJA});
    EXPECT_TRUE(partida.get_enemies_here().empty());
}

// Se ve el botín del nivel donde estoy; al juntarlo, el server manda la lista sin él.
TEST(GameState, ShowsTheLootOfMyMineLevel) {
    GameState partida(YO);
    partida.update(PlayerJoinedEvent{YO, Position{1, 1}, ZoneId{ZoneKind::CAVE, 3}, 0});
    partida.update(LootEvent{3, {Position{4, 4}, Position{6, 2}}});
    partida.update(LootEvent{1, {Position{9, 9}}});  // Otro nivel.
    ASSERT_EQ(partida.get_loot_here().size(), 2u);
    EXPECT_EQ(partida.get_loot_here()[1].x, 6);

    partida.update(LootEvent{3, {Position{6, 2}}});  // Junté el de (4, 4).
    ASSERT_EQ(partida.get_loot_here().size(), 1u);

    partida.update(PlayerMovedEvent{YO, Position{1, 1}, GRANJA});
    EXPECT_TRUE(partida.get_loot_here().empty());
}

// Se ven las llamas del nivel donde estoy; el server manda la lista entera cada vez.
TEST(GameState, ShowsTheFlamesOfMyMineLevel) {
    GameState partida(YO);
    partida.update(PlayerJoinedEvent{YO, Position{1, 1}, ZoneId{ZoneKind::CAVE, 2}, 0});
    partida.update(FlamesEvent{
            2, {FlameInfo{{4, 4}, FlameColor::BLUE}, FlameInfo{{5, 5}, FlameColor::GREEN}}});
    partida.update(FlamesEvent{0, {FlameInfo{{2, 2}, FlameColor::BLUE}}});  // Otro nivel.
    ASSERT_EQ(partida.get_flames_here().size(), 2u);
    EXPECT_EQ(partida.get_flames_here()[1].color, FlameColor::GREEN);

    // Se apagaron: llega la lista vacía.
    partida.update(FlamesEvent{2, {}});
    EXPECT_TRUE(partida.get_flames_here().empty());

    partida.update(PlayerMovedEvent{YO, Position{1, 1}, GRANJA});
    EXPECT_TRUE(partida.get_flames_here().empty());
}

TEST(GameState, ShowsTheAbandonedChestsOfMyMineLevel) {
    GameState partida(YO);
    partida.update(PlayerJoinedEvent{YO, Position{1, 1}, ZoneId{ZoneKind::CAVE, 2}, 0});
    partida.update(
            MineChestsEvent{2, {MineChestInfo{{4, 4}, false}, MineChestInfo{{6, 3}, false}}});
    partida.update(MineChestsEvent{0, {MineChestInfo{{2, 2}, false}}});  // Otro nivel.
    ASSERT_EQ(partida.get_mine_chests_here().size(), 2u);
    EXPECT_FALSE(partida.get_mine_chests_here()[1].opened);

    // Alguien abrió uno: llega la lista entera otra vez.
    partida.update(MineChestsEvent{2, {MineChestInfo{{4, 4}, false}, MineChestInfo{{6, 3}, true}}});
    EXPECT_TRUE(partida.get_mine_chests_here()[1].opened);

    partida.update(PlayerMovedEvent{YO, Position{1, 1}, GRANJA});
    EXPECT_TRUE(partida.get_mine_chests_here().empty());
}

TEST(GameState, ShowsTheBloodOfMyMineLevel) {
    GameState partida(YO);
    partida.update(PlayerJoinedEvent{YO, Position{1, 1}, ZoneId{ZoneKind::CAVE, 2}, 0});
    partida.update(BloodEvent{2, {Position{4, 4}}});
    partida.update(BloodEvent{0, {Position{2, 2}, Position{3, 3}}});  // Otro nivel.
    ASSERT_EQ(partida.get_blood_here().size(), 1u);
    EXPECT_EQ(partida.get_blood_here()[0].x, 4);

    // Se secó: llega la lista vacía.
    partida.update(BloodEvent{2, {}});
    EXPECT_TRUE(partida.get_blood_here().empty());

    partida.update(BloodEvent{2, {Position{4, 4}}});
    partida.update(PlayerMovedEvent{YO, Position{1, 1}, GRANJA});
    EXPECT_TRUE(partida.get_blood_here().empty());
}
