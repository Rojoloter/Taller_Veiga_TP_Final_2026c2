#ifndef GAME_COMPLETED_PANEL_VIEW_H
#define GAME_COMPLETED_PANEL_VIEW_H

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "../../game/game_state.h"
#include "../../render/text_renderer.h"

#include "game_completed_panel.h"

// Dibuja el cartel de felicitación encima de todo, con la partida oscurecida de
// fondo: el título, el texto y el botón "Seguir jugando".
class GameCompletedPanelView {
    SDL2pp::Renderer& renderer;
    TextRenderer titulo;
    TextRenderer texto;

public:
    // SDL_ttf tiene que estar inicializado mientras viva (ver TextRenderer).
    explicit GameCompletedPanelView(SDL2pp::Renderer& renderer);

    // Dibuja el cartel si se completaron los cinco sets y todavía no se cerró.
    void draw(const GameCompletedPanel& panel, const GameState& partida, int ancho_vista,
              int alto_vista);

    GameCompletedPanelView(const GameCompletedPanelView&) = delete;
    GameCompletedPanelView& operator=(const GameCompletedPanelView&) = delete;
};

#endif
