#include "client/hud/status_bar.h"

#include <string>

#include <gtest/gtest.h>

#include "common/messages/mine_events.h"
#include "common/messages/player_events.h"
#include "common/resources_path.h"

TEST(StatusBar, FillIsProportional) {
    EXPECT_EQ(status_bar::fill_width(100, 100, 120), 120);
    EXPECT_EQ(status_bar::fill_width(50, 100, 120), 60);
    EXPECT_EQ(status_bar::fill_width(0, 100, 120), 0);
}

// Valores fuera de rango no hacen que la barra se salga de su lugar.
TEST(StatusBar, FillStaysInsideTheBar) {
    EXPECT_EQ(status_bar::fill_width(150, 100, 120), 120);
    EXPECT_EQ(status_bar::fill_width(-5, 100, 120), 0);
}

// Antes de que llegue el estado del server el máximo es 0: barra vacía.
TEST(StatusBar, EmptyWithoutMaximum) {
    EXPECT_EQ(status_bar::fill_width(0, 0, 120), 0);
    EXPECT_FALSE(status_bar::is_low(0, 0, status_bar::LOW_ENERGY_PERCENT));
}

// Umbrales del enunciado: 20% de vida y 10% de energía.
TEST(StatusBar, LowThresholdsIncludeTheLimit) {
    EXPECT_TRUE(status_bar::is_low(20, 100, status_bar::LOW_HEALTH_PERCENT));
    EXPECT_FALSE(status_bar::is_low(21, 100, status_bar::LOW_HEALTH_PERCENT));
    EXPECT_TRUE(status_bar::is_low(10, 100, status_bar::LOW_ENERGY_PERCENT));
    EXPECT_FALSE(status_bar::is_low(11, 100, status_bar::LOW_ENERGY_PERCENT));
    // Con otro máximo (por ejemplo, después del set de pelea) se mantiene la proporción.
    EXPECT_TRUE(status_bar::is_low(12, 125, status_bar::LOW_ENERGY_PERCENT));
    EXPECT_FALSE(status_bar::is_low(13, 125, status_bar::LOW_ENERGY_PERCENT));
}

// El oro se muestra con separador de miles.
TEST(StatusBar, GoldHasThousandsSeparator) {
    EXPECT_EQ(status_bar::format_gold(0), "0");
    EXPECT_EQ(status_bar::format_gold(98), "98");
    EXPECT_EQ(status_bar::format_gold(999), "999");
    EXPECT_EQ(status_bar::format_gold(1500), "1.500");
    EXPECT_EQ(status_bar::format_gold(10000), "10.000");
    EXPECT_EQ(status_bar::format_gold(1234567), "1.234.567");
}

// El archivo de la moneda está en los assets (si faltara, el juego no arrancaría).
TEST(StatusBar, CoinIsInTheAssets) {
    for (int i = 1; i <= 4; ++i) {
        EXPECT_NO_THROW(resource("Caverns/items and trap_animation/coin/coin_" + std::to_string(i) +
                                 ".png"));
    }
}

namespace {

PlayerStatusEvent status(uint16_t vida, uint16_t energia) {
    return PlayerStatusEvent{vida, 100, energia, 100, 0};
}

}  // namespace

TEST(StatusBar, NoNotesWhenHealthy) {
    EXPECT_TRUE(status_bar::weakness_notes(status(100, 100)).empty());
    EXPECT_TRUE(status_bar::weakness_notes(PlayerStatusEvent{}).empty());  // sin estado todavía
}

// Cada debilidad tiene su aviso, que dice qué le pasa al jugador.
TEST(StatusBar, OneNotePerWeakness) {
    const auto herido = status_bar::weakness_notes(status(20, 100));
    ASSERT_EQ(herido.size(), 2u);
    EXPECT_NE(herido[0].find("daño"), std::string::npos);
    EXPECT_NE(herido[1].find("doble"), std::string::npos);

    const auto agotado = status_bar::weakness_notes(status(100, 10));
    ASSERT_EQ(agotado.size(), 1u);
    EXPECT_NE(agotado[0].find("velocidad"), std::string::npos);

    EXPECT_EQ(status_bar::weakness_notes(status(5, 5)).size(), 3u);
}

// Inconsciente no hay avisos: lo explica el cartel de pantalla completa.
TEST(StatusBar, NoNotesWhenUnconscious) {
    EXPECT_TRUE(status_bar::weakness_notes(status(0, 50)).empty());
    EXPECT_TRUE(status_bar::weakness_notes(status(50, 0)).empty());
}

TEST(StatusBar, FaintedReasonSaysWhatRanOut) {
    EXPECT_NE(status_bar::fainted_reason(status(0, 50)).find("vida"), std::string::npos);
    EXPECT_NE(status_bar::fainted_reason(status(50, 0)).find("energía"), std::string::npos);
}

// La barra de vida de un enemigo aparece cuando está herido, no sano ni muerto.
TEST(StatusBar, EnemyHealthBarOnlyWhenHurt) {
    EXPECT_FALSE(
            status_bar::shows_enemy_health(EnemyInfo{1, EnemyType::ORC, {0, 0}, true, 40, 40}));
    EXPECT_TRUE(status_bar::shows_enemy_health(EnemyInfo{1, EnemyType::ORC, {0, 0}, true, 25, 40}));
    EXPECT_FALSE(
            status_bar::shows_enemy_health(EnemyInfo{1, EnemyType::ORC, {0, 0}, false, 0, 40}));
    // La calavera no se puede matar: no tiene barra.
    EXPECT_FALSE(
            status_bar::shows_enemy_health(EnemyInfo{2, EnemyType::SKULL, {0, 0}, true, 0, 1}));
}

// Verde con más de la mitad, amarillo hasta un cuarto, rojo por debajo.
TEST(StatusBar, EnemyHealthColorGetsRedder) {
    EXPECT_GT(status_bar::enemy_health_color(40, 40).g, 150);
    EXPECT_GT(status_bar::enemy_health_color(15, 40).r, 200);
    EXPECT_GT(status_bar::enemy_health_color(15, 40).g, 150);  // Amarillo.
    EXPECT_LT(status_bar::enemy_health_color(5, 40).g, 100);   // Rojo.
}
