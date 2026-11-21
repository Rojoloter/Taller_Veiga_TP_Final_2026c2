#include "controls_panel_view.h"

#include <vector>

namespace {

// Los mismos colores que el panel de configuración.
const SDL_Color COLOR_TEXTO{240, 234, 214, 255};
const SDL_Color COLOR_TECLA{255, 214, 102, 255};
const SDL_Color COLOR_SECCION{196, 150, 94, 255};
const SDL_Color FONDO_PANEL{58, 42, 30, 240};
const SDL_Color BORDE_PANEL{196, 150, 94, 255};
const SDL_Color FONDO_BOTON{110, 78, 48, 255};

constexpr int PADDING = 24;
constexpr int ANCHO_TECLA = 175;  // Columna de las teclas (la más ancha mide ~152 px).
constexpr int ALTO_FILA = 19;
constexpr int ANTES_DE_SECCION = 8;

SDL2pp::Rect to_rect(const PanelRect& r) { return SDL2pp::Rect(r.x, r.y, r.ancho, r.alto); }

void fill(SDL2pp::Renderer& renderer, const SDL2pp::Rect& rect, const SDL_Color& color) {
    renderer.SetDrawColor(color.r, color.g, color.b, color.a);
    renderer.FillRect(rect);
}

}  // namespace

ControlsPanelView::ControlsPanelView(SDL2pp::Renderer& renderer):
        renderer(renderer),
        titulo(renderer, TAM_TITULO),
        seccion(renderer, TAM_SECCION),
        texto(renderer, TAM_TEXTO) {}

void ControlsPanelView::draw(const ControlsPanel& panel, int ancho_vista, int alto_vista) {
    if (!panel.is_open()) {
        return;
    }
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    fill(renderer, SDL2pp::Rect(0, 0, ancho_vista, alto_vista), {0, 0, 0, 150});

    const PanelRect& caja = panel.get_panel();
    fill(renderer, to_rect(caja), FONDO_PANEL);
    renderer.SetDrawColor(BORDE_PANEL.r, BORDE_PANEL.g, BORDE_PANEL.b, BORDE_PANEL.a);
    renderer.DrawRect(to_rect(caja));
    titulo.draw_centered("Controles", caja.x + caja.ancho / 2, caja.y + 16, COLOR_TEXTO);

    int y = caja.y + 56;
    for (const ControlSection& grupo: ControlsPanel::controls()) {
        seccion.draw(grupo.titulo, caja.x + PADDING, y, COLOR_SECCION);
        y += seccion.measure(grupo.titulo).y + 2;
        for (const Control& control: grupo.controles) {
            texto.draw(control.tecla, caja.x + PADDING + 8, y, COLOR_TECLA);
            texto.draw(control.accion, caja.x + PADDING + ANCHO_TECLA, y, COLOR_TEXTO);
            y += ALTO_FILA;
        }
        y += ANTES_DE_SECCION;
    }

    const PanelRect& boton = panel.get_back_button();
    fill(renderer, to_rect(boton), FONDO_BOTON);
    renderer.SetDrawColor(BORDE_PANEL.r, BORDE_PANEL.g, BORDE_PANEL.b, BORDE_PANEL.a);
    renderer.DrawRect(to_rect(boton));
    texto.draw_centered("Volver", boton.x + boton.ancho / 2,
                        boton.y + (boton.alto - texto.measure("Volver").y) / 2, COLOR_TEXTO);
    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
}
