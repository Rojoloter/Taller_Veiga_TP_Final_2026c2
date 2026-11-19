#ifndef STATUS_VIEW_H
#define STATUS_VIEW_H

#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "../game/game_state.h"
#include "../render/text_renderer.h"

// Vida y energía de mi jugador, arriba a la derecha: una barra por cada una,
// que se pone naranja cuando el jugador queda debilitado (ver status_bar.h).
class StatusView {
    static constexpr int TAM_TEXTO = 12;

    SDL2pp::Renderer& renderer;
    TextRenderer texto;

    // Una fila del panel: nombre, barra y "valor/máximo", con la esquina en (x, y).
    void draw_row(const std::string& nombre, int valor, int maximo, int x, int y,
                  const SDL_Color& color, bool baja);

public:
    // SDL_ttf tiene que estar inicializado mientras viva (ver TextRenderer).
    explicit StatusView(SDL2pp::Renderer& renderer);

    // No dibuja nada hasta que llega el primer estado del server.
    void draw(const GameState& partida, int ancho_vista);

    StatusView(const StatusView&) = delete;
    StatusView& operator=(const StatusView&) = delete;
};

#endif
