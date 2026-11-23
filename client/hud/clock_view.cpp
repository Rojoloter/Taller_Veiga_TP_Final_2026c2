#include "clock_view.h"

#include <algorithm>
#include <string>
#include <vector>

#include "game_clock.h"
#include "hud_style.h"

ClockView::ClockView(SDL2pp::Renderer& renderer): renderer(renderer), texto(renderer, TAM_TEXTO) {}

void ClockView::draw(const GameState& partida, int ancho_vista, int alto_vista) {
    draw_night(partida, ancho_vista, alto_vista);
    draw_clock(partida);
}

void ClockView::draw_night(const GameState& partida, int ancho_vista, int alto_vista) {
    const uint8_t alpha = game_clock::night_alpha(partida.get_minute_of_day());
    if (alpha == 0) {
        return;
    }
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(10, 15, 50, alpha);
    renderer.FillRect(SDL2pp::Rect(0, 0, ancho_vista, alto_vista));
    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
}

void ClockView::draw_clock(const GameState& partida) {
    constexpr int MARGEN = 8;
    constexpr int PADDING = 8;
    constexpr int ENTRE_LINEAS = 2;

    // El día, la hora y, en la mina, el nivel.
    std::vector<std::string> lineas{game_clock::format_day(partida.get_day()),
                                    game_clock::format_time(partida.get_minute_of_day())};
    const std::string nivel = game_clock::format_mine_level(partida.get_my_zone());
    if (!nivel.empty()) {
        lineas.push_back(nivel);
    }
    int ancho_texto = 0;
    int alto_texto = -ENTRE_LINEAS;
    for (const std::string& linea: lineas) {
        const SDL2pp::Point tam = texto.measure(linea);
        ancho_texto = std::max(ancho_texto, tam.x);
        alto_texto += tam.y + ENTRE_LINEAS;
    }

    const SDL2pp::Rect panel(MARGEN, MARGEN, ancho_texto + 2 * PADDING, alto_texto + 2 * PADDING);
    draw_hud_box(renderer, panel);

    const SDL_Color BLANCO{255, 255, 255, 255};
    int y = panel.y + PADDING;
    for (const std::string& linea: lineas) {
        texto.draw(linea, panel.x + PADDING, y, BLANCO);
        y += texto.measure(linea).y + ENTRE_LINEAS;
    }
}
