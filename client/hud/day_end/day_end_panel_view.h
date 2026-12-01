#ifndef DAY_END_PANEL_VIEW_H
#define DAY_END_PANEL_VIEW_H

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "../../game/game_state.h"
#include "../../render/text_renderer.h"

#include "day_end_panel.h"

// Dibuja el cartel de fin del día encima del juego: el título, el motivo y el
// botón Ok, o "Esperando a los demás jugadores..." si ya lo di.
class DayEndPanelView {
    SDL2pp::Renderer& renderer;
    TextRenderer titulo;
    TextRenderer texto;

public:
    // SDL_ttf tiene que estar inicializado mientras viva (ver TextRenderer).
    explicit DayEndPanelView(SDL2pp::Renderer& renderer);

    // Dibuja el cartel si el día terminó y se espera el Ok.
    void draw(const DayEndPanel& panel, const GameState& partida, int ancho_vista, int alto_vista);

    DayEndPanelView(const DayEndPanelView&) = delete;
    DayEndPanelView& operator=(const DayEndPanelView&) = delete;
};

#endif
