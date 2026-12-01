#include "gift_panel_view.h"

#include <string>

#include "../../../common/messages/player_events.h"

namespace {

// Los mismos tamaños y colores que el cartel de fin del día.
constexpr int TAM_TITULO = 18;
constexpr int TAM_TEXTO = 16;

const SDL_Color COLOR_TEXTO{240, 234, 214, 255};
const SDL_Color COLOR_REGALO{255, 214, 102, 255};
const SDL_Color FONDO_PANEL{58, 42, 30, 235};
const SDL_Color BORDE_PANEL{196, 150, 94, 255};
const SDL_Color FONDO_BOTON{110, 78, 48, 255};

SDL2pp::Rect to_rect(const PanelRect& r) { return SDL2pp::Rect(r.x, r.y, r.ancho, r.alto); }

}  // namespace

GiftPanelView::GiftPanelView(SDL2pp::Renderer& renderer):
        renderer(renderer), titulo(renderer, TAM_TITULO), texto(renderer, TAM_TEXTO) {}

void GiftPanelView::draw(const GiftPanel& panel, const GameState& partida) {
    const std::optional<GiftOfferedEvent>& regalo = partida.get_gift_offer();
    if (!regalo) {
        return;
    }
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    const PanelRect& caja = panel.get_panel();
    renderer.SetDrawColor(FONDO_PANEL.r, FONDO_PANEL.g, FONDO_PANEL.b, FONDO_PANEL.a);
    renderer.FillRect(to_rect(caja));
    renderer.SetDrawColor(BORDE_PANEL.r, BORDE_PANEL.g, BORDE_PANEL.b, BORDE_PANEL.a);
    renderer.DrawRect(to_rect(caja));

    const int centro_x = caja.x + caja.ancho / 2;
    titulo.draw_centered(GiftPanel::title(*regalo), centro_x, caja.y + 22, COLOR_TEXTO);
    texto.draw_centered(GiftPanel::gift_text(*regalo), centro_x, caja.y + 62, COLOR_REGALO);

    draw_button(panel.get_accept_button(), "Aceptar");
    draw_button(panel.get_reject_button(), "Rechazar");
    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
}

void GiftPanelView::draw_button(const PanelRect& boton, const std::string& etiqueta) {
    renderer.SetDrawColor(FONDO_BOTON.r, FONDO_BOTON.g, FONDO_BOTON.b, FONDO_BOTON.a);
    renderer.FillRect(to_rect(boton));
    renderer.SetDrawColor(BORDE_PANEL.r, BORDE_PANEL.g, BORDE_PANEL.b, BORDE_PANEL.a);
    renderer.DrawRect(to_rect(boton));
    const int alto_texto = texto.measure(etiqueta).y;
    texto.draw_centered(etiqueta, boton.x + boton.ancho / 2,
                        boton.y + (boton.alto - alto_texto) / 2, COLOR_TEXTO);
}
