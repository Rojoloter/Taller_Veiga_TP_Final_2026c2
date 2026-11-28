#include "client/game/movement_repeater.h"

#include <gtest/gtest.h>

#include "common/messages/player_events.h"
#include "common/messages/types.h"

namespace {

constexpr uint32_t PASO = MovementRepeater::DURACION_PASO_MS;

}  // namespace

TEST(MovementRepeater, NoStepWithoutKeysPressed) {
    MovementRepeater repetidor;
    EXPECT_EQ(repetidor.update(0), std::nullopt);
    EXPECT_EQ(repetidor.update(1000), std::nullopt);
}

TEST(MovementRepeater, FirstStepIsImmediate) {
    MovementRepeater repetidor;
    repetidor.press(Direction::UP);
    EXPECT_EQ(repetidor.update(1000), Direction::UP);
}

// Mantener la tecla da un paso cada DURACION_PASO_MS, y ninguno en el medio.
TEST(MovementRepeater, HoldingAKeyKeepsStepping) {
    MovementRepeater repetidor;
    repetidor.press(Direction::RIGHT);

    EXPECT_EQ(repetidor.update(1000), Direction::RIGHT);
    EXPECT_EQ(repetidor.update(1000 + PASO - 1), std::nullopt);
    EXPECT_EQ(repetidor.update(1000 + PASO), Direction::RIGHT);
    EXPECT_EQ(repetidor.update(1000 + 2 * PASO), Direction::RIGHT);
}

// Agotado, cada paso tarda el doble.
TEST(MovementRepeater, ExhaustedStepsTakeTwiceAsLong) {
    MovementRepeater repetidor;
    repetidor.press(Direction::LEFT);
    const uint32_t agotado = step_duration_ms(PlayerCondition::EXHAUSTED);
    EXPECT_EQ(agotado, 2 * PASO);

    EXPECT_EQ(repetidor.update(1000, agotado), Direction::LEFT);
    EXPECT_EQ(repetidor.update(1000 + PASO, agotado), std::nullopt);
    EXPECT_EQ(repetidor.update(1000 + agotado, agotado), Direction::LEFT);
}

TEST(MovementRepeater, ReleasingTheKeyStops) {
    MovementRepeater repetidor;
    repetidor.press(Direction::DOWN);
    repetidor.update(1000);

    repetidor.release(Direction::DOWN);
    EXPECT_EQ(repetidor.update(1000 + PASO), std::nullopt);
}

// Apretar y soltar rápido no permite ir más rápido que manteniendo la tecla.
TEST(MovementRepeater, TappingDoesNotGoFasterThanWalking) {
    MovementRepeater repetidor;
    repetidor.press(Direction::LEFT);
    EXPECT_EQ(repetidor.update(1000), Direction::LEFT);
    repetidor.release(Direction::LEFT);

    repetidor.press(Direction::LEFT);
    EXPECT_EQ(repetidor.update(1010), std::nullopt);
    EXPECT_EQ(repetidor.update(1000 + PASO), Direction::LEFT);
}

// Con dos teclas apretadas manda la última; al soltarla, vuelve a la anterior.
TEST(MovementRepeater, LastPressedDirectionWins) {
    MovementRepeater repetidor;
    repetidor.press(Direction::UP);
    repetidor.press(Direction::RIGHT);
    EXPECT_EQ(repetidor.update(1000), Direction::RIGHT);

    repetidor.release(Direction::RIGHT);
    EXPECT_EQ(repetidor.update(1000 + PASO), Direction::UP);
}

TEST(MovementRepeater, ClearReleasesEverything) {
    MovementRepeater repetidor;
    repetidor.press(Direction::UP);
    repetidor.press(Direction::LEFT);

    repetidor.clear();
    EXPECT_EQ(repetidor.update(1000), std::nullopt);
}
