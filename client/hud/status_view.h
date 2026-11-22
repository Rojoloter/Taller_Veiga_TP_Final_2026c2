#ifndef STATUS_VIEW_H
#define STATUS_VIEW_H

#include <array>
#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "../game/game_state.h"
#include "../render/text_renderer.h"

// Vida, energía y oro de mi jugador, arriba a la derecha: una barra por la vida
// y otra por la energía, que se ponen naranja cuando el jugador queda
// debilitado (ver status_bar.h), y el oro con una moneda girando. Debilitado,
// abajo del panel se explica qué significa.
class StatusView {
    static constexpr int TAM_TEXTO = 12;

    // La moneda gira: un frame por imagen, cambiando cada FRAME_MONEDA_MS.
    static constexpr int FRAMES_MONEDA = 4;
    static constexpr Uint32 FRAME_MONEDA_MS = 150;

    SDL2pp::Renderer& renderer;
    TextRenderer texto;
    std::array<SDL2pp::Texture, FRAMES_MONEDA> moneda;

    // Una fila del panel: nombre, barra y "valor/máximo", con la esquina en (x, y).
    void draw_row(const std::string& nombre, int valor, int maximo, int x, int y,
                  const SDL_Color& color, bool baja);
    // La fila del oro: nombre, moneda girando y la cantidad.
    void draw_gold(uint32_t oro, int x, int y);
    // Debajo del panel, qué significa estar debilitado (status_bar::weakness_notes).
    void draw_weakness_notes(const std::vector<std::string>& avisos, const SDL2pp::Rect& panel);

public:
    // SDL_ttf tiene que estar inicializado mientras viva (ver TextRenderer).
    explicit StatusView(SDL2pp::Renderer& renderer);

    // No dibuja nada hasta que llega el primer estado del server.
    void draw(const GameState& partida, int ancho_vista);

    StatusView(const StatusView&) = delete;
    StatusView& operator=(const StatusView&) = delete;
};

#endif
