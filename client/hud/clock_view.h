#ifndef CLOCK_VIEW_H
#define CLOCK_VIEW_H

#include <SDL2pp/SDL2pp.hh>

#include "../game/game_state.h"
#include "../render/text_renderer.h"

// El paso del tiempo en pantalla: oscurece el mundo a la noche y muestra el
// día y la hora arriba a la izquierda.
class ClockView {
    static constexpr int TAM_TEXTO = 16;

    SDL2pp::Renderer& renderer;
    TextRenderer texto;

    void draw_night(const GameState& partida, int ancho_vista, int alto_vista);
    void draw_clock(const GameState& partida);

public:
    // SDL_ttf tiene que estar inicializado mientras viva (ver TextRenderer).
    explicit ClockView(SDL2pp::Renderer& renderer);

    void draw(const GameState& partida, int ancho_vista, int alto_vista);

    ClockView(const ClockView&) = delete;
    ClockView& operator=(const ClockView&) = delete;
};

#endif
