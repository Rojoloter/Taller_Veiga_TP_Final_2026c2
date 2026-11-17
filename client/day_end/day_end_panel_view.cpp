#include "day_end_panel_view.h"

namespace {

// Los mismos tamaños y colores que el panel de configuración.
constexpr int TAM_TITULO = 22;
constexpr int TAM_TEXTO = 16;

const SDL_Color COLOR_TEXTO{240, 234, 214, 255};
const SDL_Color COLOR_ESPERA{255, 214, 102, 255};
const SDL_Color FONDO_PANEL{58, 42, 30, 235};
const SDL_Color BORDE_PANEL{196, 150, 94, 255};
const SDL_Color FONDO_BOTON{110, 78, 48, 255};

SDL2pp::Rect to_rect(const PanelRect& r) { return SDL2pp::Rect(r.x, r.y, r.ancho, r.alto); }

}  // namespace

DayEndPanelView::DayEndPanelView(SDL2pp::Renderer& renderer):
        renderer(renderer), titulo(renderer, TAM_TITULO), texto(renderer, TAM_TEXTO) {}

void DayEndPanelView::draw(const DayEndPanel& panel, const GameState& partida, int ancho_vista,
                           int alto_vista) {
    if (!partida.is_waiting_ok()) {
        return;
    }
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);

    // La partida queda de fondo, oscurecida: nadie se mueve hasta el día siguiente.
    renderer.SetDrawColor(0, 0, 0, 160);
    renderer.FillRect(SDL2pp::Rect(0, 0, ancho_vista, alto_vista));

    const PanelRect& caja = panel.get_panel();
    renderer.SetDrawColor(FONDO_PANEL.r, FONDO_PANEL.g, FONDO_PANEL.b, FONDO_PANEL.a);
    renderer.FillRect(to_rect(caja));
    renderer.SetDrawColor(BORDE_PANEL.r, BORDE_PANEL.g, BORDE_PANEL.b, BORDE_PANEL.a);
    renderer.DrawRect(to_rect(caja));

    const int centro_x = caja.x + caja.ancho / 2;
    titulo.draw_centered(DayEndPanel::title(partida.get_day()), centro_x, caja.y + 24, COLOR_TEXTO);
    texto.draw_centered(DayEndPanel::reason_text(partida.get_day_end_reason()), centro_x,
                        caja.y + 72, COLOR_TEXTO);

    const PanelRect& boton = panel.get_ok_button();
    if (partida.has_confirmed_ok()) {
        texto.draw_centered("Esperando a los demás jugadores...", centro_x,
                            boton.y + (boton.alto - texto.measure("E").y) / 2, COLOR_ESPERA);
    } else {
        renderer.SetDrawColor(FONDO_BOTON.r, FONDO_BOTON.g, FONDO_BOTON.b, FONDO_BOTON.a);
        renderer.FillRect(to_rect(boton));
        renderer.SetDrawColor(BORDE_PANEL.r, BORDE_PANEL.g, BORDE_PANEL.b, BORDE_PANEL.a);
        renderer.DrawRect(to_rect(boton));
        const int alto_texto = texto.measure("Ok").y;
        texto.draw_centered("Ok", centro_x, boton.y + (boton.alto - alto_texto) / 2, COLOR_TEXTO);
    }

    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
}
