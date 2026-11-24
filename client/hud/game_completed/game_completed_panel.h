#ifndef GAME_COMPLETED_PANEL_H
#define GAME_COMPLETED_PANEL_H

#include <string>
#include <vector>

#include "../../settings/settings_panel.h"

// El cartel de felicitación cuando se completan los cinco sets del centro
// comunitario: se terminó el juego. Tiene un botón para cerrarlo y seguir
// jugando en el mismo mundo (también se cierra con Enter o ESC).
//
// Es solo la lógica (dónde está el botón y qué dice el cartel), sin SDL, para
// poder testearla. Lo dibuja GameCompletedPanelView; cuándo se muestra lo dice
// el GameState (is_game_completed_shown).
class GameCompletedPanel {
    PanelRect panel;
    PanelRect boton_seguir;

public:
    static constexpr int ANCHO_PANEL = 440;
    static constexpr int ALTO_PANEL = 230;

    // El cartel se centra en una vista de ancho_vista x alto_vista píxeles.
    GameCompletedPanel(int ancho_vista, int alto_vista);

    // True si (x, y) cae sobre el botón "Seguir jugando".
    bool is_continue_button(int x, int y) const;

    const PanelRect& get_panel() const { return panel; }
    const PanelRect& get_continue_button() const { return boton_seguir; }

    static std::string title();
    // Las líneas del texto, debajo del título.
    static std::vector<std::string> text();
    static std::string button_text() { return "Seguir jugando"; }
};

#endif
