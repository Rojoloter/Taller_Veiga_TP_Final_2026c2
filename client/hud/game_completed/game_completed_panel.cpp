#include "game_completed_panel.h"

namespace {

constexpr int ANCHO_BOTON = 170;
constexpr int ALTO_BOTON = 36;
constexpr int MARGEN_ABAJO = 22;  // Entre el botón y el borde de abajo del cartel.

}  // namespace

GameCompletedPanel::GameCompletedPanel(int ancho_vista, int alto_vista):
        panel{(ancho_vista - ANCHO_PANEL) / 2, (alto_vista - ALTO_PANEL) / 2, ANCHO_PANEL,
              ALTO_PANEL},
        boton_seguir{panel.x + (ANCHO_PANEL - ANCHO_BOTON) / 2,
                     panel.y + ALTO_PANEL - MARGEN_ABAJO - ALTO_BOTON, ANCHO_BOTON, ALTO_BOTON} {}

bool GameCompletedPanel::is_continue_button(int x, int y) const {
    return boton_seguir.contains(x, y);
}

std::string GameCompletedPanel::title() { return "¡Felicitaciones!"; }

std::vector<std::string> GameCompletedPanel::text() {
    return {"Completaron los cinco sets del centro comunitario.",
            "El pueblo está agradecido: terminaron el juego.",
            "Pueden seguir jugando en este mundo."};
}
