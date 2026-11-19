#include "client/hud/status_bar.h"

#include <gtest/gtest.h>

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
