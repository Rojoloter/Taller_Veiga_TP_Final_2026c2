#ifndef GIFT_PANEL_VIEW_H
#define GIFT_PANEL_VIEW_H

#include <string>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "../../game/game_state.h"
#include "../../render/text_renderer.h"

#include "gift_panel.h"

// Dibuja el cartel del regalo que me ofrecen: quién, qué y los botones
// Aceptar y Rechazar. A diferencia del fin del día, no oscurece la partida:
// el juego sigue mientras se decide.
class GiftPanelView {
    SDL2pp::Renderer& renderer;
    TextRenderer titulo;
    TextRenderer texto;

    void draw_button(const PanelRect& boton, const std::string& etiqueta);

public:
    // SDL_ttf tiene que estar inicializado mientras viva (ver TextRenderer).
    explicit GiftPanelView(SDL2pp::Renderer& renderer);

    // Dibuja el cartel si hay un regalo esperando respuesta.
    void draw(const GiftPanel& panel, const GameState& partida);

    GiftPanelView(const GiftPanelView&) = delete;
    GiftPanelView& operator=(const GiftPanelView&) = delete;
};

#endif
