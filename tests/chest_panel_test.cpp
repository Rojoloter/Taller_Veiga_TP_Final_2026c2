#include "client/hud/chest/chest_panel.h"

#include <set>
#include <utility>

#include <gtest/gtest.h>

#include "client/game/game_state.h"
#include "common/messages/types.h"
#include "common/messages/world_events.h"

namespace {

constexpr int ANCHO = 640;
constexpr int Y_BARRA = 592;  // Donde empieza la barra de inventario en una vista de 640.
constexpr PlayerId YO = 1;

}  // namespace

// --- El panel ---

// Los 30 casilleros entran en el panel, sin pisarse, y el panel termina arriba de la barra.
TEST(ChestPanel, SlotsFitAboveTheHotbar) {
    const ChestPanel panel(ANCHO, Y_BARRA);
    const PanelRect& caja = panel.get_panel();
    EXPECT_GE(caja.x, 0);
    EXPECT_LE(caja.x + caja.ancho, ANCHO);
    EXPECT_LT(caja.y + caja.alto, Y_BARRA);

    std::set<std::pair<int, int>> esquinas;
    for (size_t i = 0; i < CHEST_SLOTS; ++i) {
        const PanelRect lugar = panel.slot_rect(i);
        EXPECT_GE(lugar.x, caja.x);
        EXPECT_LE(lugar.y + lugar.alto, caja.y + caja.alto);
        esquinas.insert({lugar.x, lugar.y});
    }
    EXPECT_EQ(esquinas.size(), CHEST_SLOTS);
}

// Un click en el medio de un casillero lo encuentra; en el borde del panel, no.
TEST(ChestPanel, FindsTheSlotUnderTheMouse) {
    const ChestPanel panel(ANCHO, Y_BARRA);
    for (const size_t i: {size_t{0}, size_t{9}, size_t{10}, size_t{29}}) {
        const PanelRect lugar = panel.slot_rect(i);
        EXPECT_EQ(panel.slot_at(lugar.x + lugar.ancho / 2, lugar.y + lugar.alto / 2),
                  std::optional<size_t>(i));
    }
    const PanelRect& caja = panel.get_panel();
    EXPECT_FALSE(panel.slot_at(caja.x + 1, caja.y + 1).has_value());
    EXPECT_TRUE(panel.contains(caja.x + 1, caja.y + 1));
}

// La cruz para cerrar está dentro del panel y no es un casillero.
TEST(ChestPanel, CloseButtonIsNotASlot) {
    const ChestPanel panel(ANCHO, Y_BARRA);
    const PanelRect& cerrar = panel.get_close_button();
    const int x = cerrar.x + cerrar.ancho / 2;
    const int y = cerrar.y + cerrar.alto / 2;
    EXPECT_TRUE(panel.is_close_button(x, y));
    EXPECT_FALSE(panel.slot_at(x, y).has_value());
    EXPECT_TRUE(panel.contains(x, y));
}

// --- El cofre abierto en el GameState ---

TEST(ChestPanel, ServerOpensAndClosesTheChest) {
    GameState partida(YO);
    EXPECT_FALSE(partida.get_open_chest().has_value());

    ChestContentsEvent cofre{};
    cofre.contents[3] = InventorySlot{ItemType::EGG, 4, ItemQuality::NONE};
    partida.update(cofre);
    ASSERT_TRUE(partida.get_open_chest().has_value());
    EXPECT_EQ((*partida.get_open_chest())[3].quantity, 4);

    partida.update(ChestClosedEvent{});  // Me alejé.
    EXPECT_FALSE(partida.get_open_chest().has_value());
}

// Al cerrarlo yo (ESC o la cruz) se cierra sin esperar al server.
TEST(ChestPanel, ClosingItMyself) {
    GameState partida(YO);
    partida.update(ChestContentsEvent{});
    partida.close_chest();
    EXPECT_FALSE(partida.get_open_chest().has_value());
}
