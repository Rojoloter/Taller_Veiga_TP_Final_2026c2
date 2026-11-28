#ifndef DAY_END_PANEL_H
#define DAY_END_PANEL_H

#include <string>

#include "../../../common/messages/world_events.h"
#include "../../settings/settings_panel.h"

// Cartel que aparece cuando termina el día (a las 2:00 AM o porque todos
// quedaron inconscientes). El día siguiente arranca recién cuando todos los
// jugadores dieron el Ok, y al darlo el server guarda la partida.
//
// Es solo la lógica (dónde está el botón y qué dice el cartel), sin SDL, para
// poder testearla. Lo dibuja DayEndPanelView; cuándo se muestra lo dice el
// GameState (is_waiting_ok).
class DayEndPanel {
    PanelRect panel;
    PanelRect boton_ok;

public:
    static constexpr int ANCHO_PANEL = 360;
    static constexpr int ALTO_PANEL = 190;

    // El cartel se centra en una vista de ancho_vista x alto_vista píxeles.
    DayEndPanel(int ancho_vista, int alto_vista);

    // True si (x, y) cae sobre el botón Ok.
    bool is_ok_button(int x, int y) const;

    const PanelRect& get_panel() const { return panel; }
    const PanelRect& get_ok_button() const { return boton_ok; }

    // "Terminó el día 3"
    static std::string title(int dia);
    // Por qué terminó el día, para mostrarlo debajo del título.
    static std::string reason_text(DayEndReason motivo);
};

#endif
