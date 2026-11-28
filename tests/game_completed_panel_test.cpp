#include "client/hud/game_completed/game_completed_panel.h"

#include <gtest/gtest.h>

#include "client/game/game_state.h"
#include "common/messages/world_events.h"

namespace {

constexpr int ANCHO = 640;
constexpr int ALTO = 640;

}  // namespace

// El cartel entra en la vista y el botón está adentro del cartel.
TEST(GameCompletedPanel, ButtonIsInsideThePanel) {
    const GameCompletedPanel panel(ANCHO, ALTO);
    const PanelRect& caja = panel.get_panel();
    const PanelRect& boton = panel.get_continue_button();
    EXPECT_GE(caja.x, 0);
    EXPECT_LE(caja.x + caja.ancho, ANCHO);
    EXPECT_GE(boton.y, caja.y);
    EXPECT_LE(boton.y + boton.alto, caja.y + caja.alto);
    EXPECT_TRUE(panel.is_continue_button(boton.x + 1, boton.y + 1));
    EXPECT_FALSE(panel.is_continue_button(caja.x + 1, caja.y + 1));
}

TEST(GameCompletedPanel, SaysTheGameIsOverButContinues) {
    EXPECT_FALSE(GameCompletedPanel::title().empty());
    EXPECT_EQ(GameCompletedPanel::text().size(), 3u);
    EXPECT_EQ(GameCompletedPanel::button_text(), "Seguir jugando");
}

// El server avisa que se terminó; al cerrarlo, la partida sigue.
TEST(GameCompletedPanel, ShownUntilClosed) {
    GameState partida(1);
    EXPECT_FALSE(partida.is_game_completed_shown());
    partida.update(GameCompletedEvent{});
    EXPECT_TRUE(partida.is_game_completed_shown());
    partida.dismiss_game_completed();
    EXPECT_FALSE(partida.is_game_completed_shown());
}
