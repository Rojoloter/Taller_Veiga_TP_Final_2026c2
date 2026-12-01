#include "status_view.h"

#include <algorithm>
#include <string>
#include <vector>

#include "../../common/messages/player_events.h"
#include "../../common/resources_path.h"

#include "hud_style.h"
#include "status_bar.h"

namespace {

constexpr int MARGEN = 8;
constexpr int PADDING = 8;
constexpr int ANCHO_NOMBRE = 52;  // Columna de "Vida" / "Energía".
constexpr int ANCHO_BARRA = 96;
constexpr int ALTO_BARRA = 10;
constexpr int SEPARACION_NUMEROS = 6;
constexpr int ANCHO_NUMEROS = 52;  // Columna de "100/100".
constexpr int ALTO_FILA = 18;
constexpr int ANCHO_PANEL =
        2 * PADDING + ANCHO_NOMBRE + ANCHO_BARRA + SEPARACION_NUMEROS + ANCHO_NUMEROS;
constexpr int FILAS = 3;  // Vida, energía y oro.
constexpr int ALTO_PANEL = 2 * PADDING + FILAS * ALTO_FILA;
constexpr int TAM_MONEDA = 16;
constexpr int SEPARACION_AVISOS = 4;  // Entre el panel y el recuadro de avisos.

const char* const MONEDA = "Caverns/items and trap_animation/coin/coin_";

const SDL_Color BLANCO{255, 255, 255, 255};
const SDL_Color COLOR_VIDA{214, 64, 64, 255};
const SDL_Color COLOR_ENERGIA{108, 186, 72, 255};
// Debilitado: con poca vida o poca energía la barra se pone naranja.
const SDL_Color COLOR_BAJO{240, 150, 40, 255};
const SDL_Color COLOR_ORO{255, 214, 70, 255};

std::string coin_file(int frame) { return MONEDA + std::to_string(frame + 1) + ".png"; }

}  // namespace

StatusView::StatusView(SDL2pp::Renderer& renderer):
        renderer(renderer),
        texto(renderer, TAM_TEXTO),
        moneda{SDL2pp::Texture(renderer, resource(coin_file(0))),
               SDL2pp::Texture(renderer, resource(coin_file(1))),
               SDL2pp::Texture(renderer, resource(coin_file(2))),
               SDL2pp::Texture(renderer, resource(coin_file(3)))} {}

void StatusView::draw(const GameState& partida, int ancho_vista) {
    const PlayerStatusEvent& estado = partida.get_status();
    if (estado.max_health == 0 || estado.max_energy == 0) {
        return;  // Todavía no llegó el estado del server.
    }
    const SDL2pp::Rect panel(ancho_vista - MARGEN - ANCHO_PANEL, MARGEN, ANCHO_PANEL, ALTO_PANEL);
    draw_hud_box(renderer, panel);

    const int x = panel.x + PADDING;
    const int y = panel.y + PADDING;
    draw_row("Vida", estado.health, estado.max_health, x, y, COLOR_VIDA,
             status_bar::is_low(estado.health, estado.max_health, status_bar::LOW_HEALTH_PERCENT));
    draw_row("Energía", estado.energy, estado.max_energy, x, y + ALTO_FILA, COLOR_ENERGIA,
             status_bar::is_low(estado.energy, estado.max_energy, status_bar::LOW_ENERGY_PERCENT));
    draw_gold(estado.gold, x, y + 2 * ALTO_FILA);
    draw_weakness_notes(status_bar::weakness_notes(estado), panel);
}

void StatusView::draw_weakness_notes(const std::vector<std::string>& avisos,
                                     const SDL2pp::Rect& panel) {
    if (avisos.empty()) {
        return;
    }
    // Un recuadro aparte, pegado debajo del panel y alineado a su derecha; tan
    // ancho como el aviso más largo.
    int ancho_texto = 0;
    for (const std::string& aviso: avisos) {
        ancho_texto = std::max(ancho_texto, texto.measure(aviso).x);
    }
    const int ancho = ancho_texto + 2 * PADDING;
    const int alto = static_cast<int>(avisos.size()) * ALTO_FILA + PADDING;
    const SDL2pp::Rect caja(panel.x + panel.w - ancho, panel.y + panel.h + SEPARACION_AVISOS, ancho,
                            alto);
    draw_hud_box(renderer, caja);
    int y = caja.y + PADDING / 2;
    for (const std::string& aviso: avisos) {
        texto.draw(aviso, caja.x + PADDING, y + (ALTO_FILA - texto.measure(aviso).y) / 2,
                   COLOR_BAJO);
        y += ALTO_FILA;
    }
}

void StatusView::draw_gold(uint32_t oro, int x, int y) {
    const int y_texto = y + (ALTO_FILA - texto.measure("Oro").y) / 2;
    texto.draw("Oro", x, y_texto, BLANCO);

    const Uint32 frame = (SDL_GetTicks() / FRAME_MONEDA_MS) % FRAMES_MONEDA;
    renderer.Copy(moneda[frame], SDL2pp::NullOpt,
                  SDL2pp::Rect(x + ANCHO_NOMBRE, y + (ALTO_FILA - TAM_MONEDA) / 2, TAM_MONEDA,
                               TAM_MONEDA));
    texto.draw(status_bar::format_gold(oro), x + ANCHO_NOMBRE + TAM_MONEDA + 4, y_texto, COLOR_ORO);
}

void StatusView::draw_row(const std::string& nombre, int valor, int maximo, int x, int y,
                          const SDL_Color& color, bool baja) {
    const int alto_texto = texto.measure(nombre).y;
    const int y_texto = y + (ALTO_FILA - alto_texto) / 2;
    texto.draw(nombre, x, y_texto, BLANCO);

    const SDL2pp::Rect barra(x + ANCHO_NOMBRE, y + (ALTO_FILA - ALTO_BARRA) / 2, ANCHO_BARRA,
                             ALTO_BARRA);
    renderer.SetDrawColor(45, 35, 28, 255);
    renderer.FillRect(barra);
    const SDL_Color relleno = baja ? COLOR_BAJO : color;
    renderer.SetDrawColor(relleno.r, relleno.g, relleno.b, 255);
    renderer.FillRect(SDL2pp::Rect(barra.x, barra.y, status_bar::fill_width(valor, maximo, barra.w),
                                   barra.h));
    renderer.SetDrawColor(150, 120, 80, 255);
    renderer.DrawRect(barra);

    texto.draw(std::to_string(valor) + "/" + std::to_string(maximo),
               barra.x + barra.w + SEPARACION_NUMEROS, y_texto, baja ? COLOR_BAJO : BLANCO);
}
