#include "client/hud/day_end/day_end_panel.h"

#include <gtest/gtest.h>

#include "common/messages/world_events.h"

namespace {

constexpr int ANCHO_VISTA = 640;
constexpr int ALTO_VISTA = 640;

}  // namespace

TEST(DayEndPanel, IsCenteredInTheView) {
    const DayEndPanel panel(ANCHO_VISTA, ALTO_VISTA);
    const PanelRect& caja = panel.get_panel();
    EXPECT_EQ(caja.x + caja.ancho / 2, ANCHO_VISTA / 2);
    EXPECT_EQ(caja.y + caja.alto / 2, ALTO_VISTA / 2);
}

TEST(DayEndPanel, OkButtonIsInsideThePanel) {
    const DayEndPanel panel(ANCHO_VISTA, ALTO_VISTA);
    const PanelRect& caja = panel.get_panel();
    const PanelRect& boton = panel.get_ok_button();
    EXPECT_GE(boton.x, caja.x);
    EXPECT_GE(boton.y, caja.y);
    EXPECT_LE(boton.x + boton.ancho, caja.x + caja.ancho);
    EXPECT_LE(boton.y + boton.alto, caja.y + caja.alto);
}

TEST(DayEndPanel, ClickOnTheOkButton) {
    const DayEndPanel panel(ANCHO_VISTA, ALTO_VISTA);
    const PanelRect& boton = panel.get_ok_button();
    EXPECT_TRUE(panel.is_ok_button(boton.x + boton.ancho / 2, boton.y + boton.alto / 2));
    EXPECT_FALSE(panel.is_ok_button(boton.x - 1, boton.y));
    EXPECT_FALSE(panel.is_ok_button(0, 0));
}

TEST(DayEndPanel, TitleAndReason) {
    EXPECT_EQ(DayEndPanel::title(3), "Terminó el día 3");
    EXPECT_EQ(DayEndPanel::reason_text(DayEndReason::CLOCK), "Son las 2:00 AM: hora de descansar.");
    EXPECT_EQ(DayEndPanel::reason_text(DayEndReason::ALL_UNCONSCIOUS),
              "Todos los jugadores quedaron inconscientes.");
}
