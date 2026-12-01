#ifndef GIFT_PANEL_H
#define GIFT_PANEL_H

#include <string>

#include "../../../common/messages/player_events.h"
#include "../../settings/settings_panel.h"

// Cartel que aparece cuando otro jugador me ofrece un regalo: qué me regala y
// los botones Aceptar y Rechazar. Mientras está abierto, los clicks van al
// cartel; el teclado sigue andando (se puede caminar y chatear).
//
// Es solo la lógica (dónde están los botones y qué dice el cartel), sin SDL,
// para poder testearla. Lo dibuja GiftPanelView; cuándo se muestra lo dice el
// GameState (get_gift_offer).
class GiftPanel {
    PanelRect panel;
    PanelRect boton_aceptar;
    PanelRect boton_rechazar;

public:
    static constexpr int ANCHO_PANEL = 380;
    static constexpr int ALTO_PANEL = 170;

    // El cartel se centra en una vista de ancho_vista x alto_vista píxeles.
    GiftPanel(int ancho_vista, int alto_vista);

    bool is_accept_button(int x, int y) const;
    bool is_reject_button(int x, int y) const;

    const PanelRect& get_panel() const { return panel; }
    const PanelRect& get_accept_button() const { return boton_aceptar; }
    const PanelRect& get_reject_button() const { return boton_rechazar; }

    // "Ana te quiere regalar:"
    static std::string title(const GiftOfferedEvent& regalo);
    // "papa (excelente) x3"
    static std::string gift_text(const GiftOfferedEvent& regalo);
};

#endif
