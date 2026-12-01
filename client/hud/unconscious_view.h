#ifndef UNCONSCIOUS_VIEW_H
#define UNCONSCIOUS_VIEW_H

#include <SDL2pp/SDL2pp.hh>

#include "../game/game_state.h"
#include "../render/text_renderer.h"

// Cartel de pantalla completa mientras mi jugador está inconsciente (vida o
// energía en 0): oscurece la partida y explica qué pasó y qué pasa mañana. Si
// no, el jugador solo ve que no se puede mover.
class UnconsciousView {
    SDL2pp::Renderer& renderer;
    TextRenderer titulo;
    TextRenderer texto;

public:
    // SDL_ttf tiene que estar inicializado mientras viva (ver TextRenderer).
    explicit UnconsciousView(SDL2pp::Renderer& renderer);

    // No dibuja nada si estoy consciente o si ya terminó el día (ahí se ve el
    // cartel de fin del día).
    void draw(const GameState& partida, int ancho_vista, int alto_vista);

    UnconsciousView(const UnconsciousView&) = delete;
    UnconsciousView& operator=(const UnconsciousView&) = delete;
};

#endif
