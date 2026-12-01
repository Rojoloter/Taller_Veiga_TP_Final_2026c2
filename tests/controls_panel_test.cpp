#include "client/hud/controls/controls_panel.h"

#include <set>
#include <string>

#include <gtest/gtest.h>

namespace {

constexpr int ANCHO_VISTA = 640;
constexpr int ALTO_VISTA = 640;

}  // namespace

TEST(ControlsPanel, StartsClosedAndOpens) {
    ControlsPanel panel(ANCHO_VISTA, ALTO_VISTA);
    EXPECT_FALSE(panel.is_open());
    panel.open();
    EXPECT_TRUE(panel.is_open());
    panel.toggle();
    EXPECT_FALSE(panel.is_open());
}

TEST(ControlsPanel, FitsInTheView) {
    const ControlsPanel panel(ANCHO_VISTA, ALTO_VISTA);
    const PanelRect& caja = panel.get_panel();
    EXPECT_GE(caja.x, 0);
    EXPECT_GE(caja.y, 0);
    EXPECT_LE(caja.x + caja.ancho, ANCHO_VISTA);
    EXPECT_LE(caja.y + caja.alto, ALTO_VISTA);
}

TEST(ControlsPanel, BackButtonCloses) {
    ControlsPanel panel(ANCHO_VISTA, ALTO_VISTA);
    panel.open();
    panel.mouse_down(0, 0);  // Fuera del botón: no pasa nada.
    EXPECT_TRUE(panel.is_open());

    const PanelRect& volver = panel.get_back_button();
    panel.mouse_down(volver.x + volver.ancho / 2, volver.y + volver.alto / 2);
    EXPECT_FALSE(panel.is_open());
}

// Están todas las teclas del juego (si se agrega una, va en controls()).
TEST(ControlsPanel, ListsEveryControl) {
    std::set<std::string> teclas;
    for (const ControlSection& seccion: ControlsPanel::controls()) {
        EXPECT_FALSE(seccion.titulo.empty());
        EXPECT_FALSE(seccion.controles.empty());
        for (const Control& control: seccion.controles) {
            EXPECT_FALSE(control.accion.empty()) << control.tecla;
            teclas.insert(control.tecla);
        }
    }
    for (const std::string tecla: {"Flechas / WASD", "Clic izquierdo", "Clic derecho", "Enter", "M",
                                   "ESC", "H", "/comprar producto N"}) {
        EXPECT_EQ(teclas.count(tecla), 1u) << tecla;
    }
}
