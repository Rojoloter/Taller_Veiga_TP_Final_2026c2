#include "clock_view.h"

#include <algorithm>
#include <string>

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

    const std::string dia = game_clock::format_day(partida.get_day());
    const std::string hora = game_clock::format_time(partida.get_minute_of_day());
    const SDL2pp::Point tam_dia = texto.measure(dia);
    const SDL2pp::Point tam_hora = texto.measure(hora);
    const int ancho_texto = std::max(tam_dia.x, tam_hora.x);
    const int alto_texto = tam_dia.y + ENTRE_LINEAS + tam_hora.y;

    const SDL2pp::Rect panel(MARGEN, MARGEN, ancho_texto + 2 * PADDING, alto_texto + 2 * PADDING);
    draw_hud_box(renderer, panel);

    const SDL_Color BLANCO{255, 255, 255, 255};
    texto.draw(dia, panel.x + PADDING, panel.y + PADDING, BLANCO);
    texto.draw(hora, panel.x + PADDING, panel.y + PADDING + tam_dia.y + ENTRE_LINEAS, BLANCO);
}
