#include "game_completed_panel_view.h"

#include <string>

namespace {

constexpr int TAM_TITULO = 26;
constexpr int TAM_TEXTO = 15;
constexpr int ENTRE_LINEAS = 24;

// Los colores del cartel de fin del día, con el título en dorado.
const SDL_Color COLOR_TITULO{255, 214, 102, 255};
const SDL_Color COLOR_TEXTO{240, 234, 214, 255};
const SDL_Color FONDO_PANEL{58, 42, 30, 240};
const SDL_Color BORDE_PANEL{196, 150, 94, 255};
const SDL_Color FONDO_BOTON{110, 78, 48, 255};

SDL2pp::Rect to_rect(const PanelRect& r) { return SDL2pp::Rect(r.x, r.y, r.ancho, r.alto); }

}  // namespace

GameCompletedPanelView::GameCompletedPanelView(SDL2pp::Renderer& renderer):
        renderer(renderer), titulo(renderer, TAM_TITULO), texto(renderer, TAM_TEXTO) {}

void GameCompletedPanelView::draw(const GameCompletedPanel& panel, const GameState& partida,
                                  int ancho_vista, int alto_vista) {
    if (!partida.is_game_completed_shown()) {
        return;
    }
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    // La partida queda de fondo, oscurecida.
    renderer.SetDrawColor(0, 0, 0, 170);
    renderer.FillRect(SDL2pp::Rect(0, 0, ancho_vista, alto_vista));

    const PanelRect& caja = panel.get_panel();
    renderer.SetDrawColor(FONDO_PANEL.r, FONDO_PANEL.g, FONDO_PANEL.b, FONDO_PANEL.a);
    renderer.FillRect(to_rect(caja));
    // Borde doble, para que se note que es especial.
    renderer.SetDrawColor(BORDE_PANEL.r, BORDE_PANEL.g, BORDE_PANEL.b, BORDE_PANEL.a);
    renderer.DrawRect(to_rect(caja));
    renderer.DrawRect(SDL2pp::Rect(caja.x + 3, caja.y + 3, caja.ancho - 6, caja.alto - 6));

    const int centro_x = caja.x + caja.ancho / 2;
    titulo.draw_centered(GameCompletedPanel::title(), centro_x, caja.y + 22, COLOR_TITULO);
    int y = caja.y + 76;
    for (const std::string& linea: GameCompletedPanel::text()) {
        texto.draw_centered(linea, centro_x, y, COLOR_TEXTO);
        y += ENTRE_LINEAS;
    }

    const PanelRect& boton = panel.get_continue_button();
    renderer.SetDrawColor(FONDO_BOTON.r, FONDO_BOTON.g, FONDO_BOTON.b, FONDO_BOTON.a);
    renderer.FillRect(to_rect(boton));
    renderer.SetDrawColor(BORDE_PANEL.r, BORDE_PANEL.g, BORDE_PANEL.b, BORDE_PANEL.a);
    renderer.DrawRect(to_rect(boton));
    const std::string etiqueta = GameCompletedPanel::button_text();
    texto.draw_centered(etiqueta, centro_x, boton.y + (boton.alto - texto.measure(etiqueta).y) / 2,
                        COLOR_TEXTO);
    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
}
