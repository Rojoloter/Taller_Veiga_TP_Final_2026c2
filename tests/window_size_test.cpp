#include "client/render/window_size.h"

#include <gtest/gtest.h>

// En un monitor 1080p (sin la barra de tareas) la ventana se abre bastante más
// grande que el juego, y cuadrada.
TEST(WindowSize, UsesMostOfTheScreenHeight) {
    EXPECT_EQ(window_size::initial_side(1920, 1040, 640), 936);
}

// Manda el lado más corto: en una pantalla vertical, el ancho.
TEST(WindowSize, FitsTheShortestSide) { EXPECT_EQ(window_size::initial_side(900, 1600, 640), 810); }

// En una pantalla chica nunca queda más chica que el juego.
TEST(WindowSize, NeverSmallerThanTheGame) {
    EXPECT_EQ(window_size::initial_side(800, 600, 640), 640);
}
