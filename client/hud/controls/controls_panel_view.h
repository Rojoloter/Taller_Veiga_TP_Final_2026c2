#ifndef CONTROLS_PANEL_VIEW_H
#define CONTROLS_PANEL_VIEW_H

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "../../render/text_renderer.h"

#include "controls_panel.h"

// Dibuja la pantalla de controles encima del juego: por cada sección, su
// título y una fila por control (la tecla a la izquierda y qué hace).
class ControlsPanelView {
    static constexpr int TAM_TITULO = 22;
    static constexpr int TAM_SECCION = 15;
    static constexpr int TAM_TEXTO = 13;

    SDL2pp::Renderer& renderer;
    TextRenderer titulo;
    TextRenderer seccion;
    TextRenderer texto;

public:
    // SDL_ttf tiene que estar inicializado mientras viva (ver TextRenderer).
    explicit ControlsPanelView(SDL2pp::Renderer& renderer);

    // Dibuja la pantalla si está abierta.
    void draw(const ControlsPanel& panel, int ancho_vista, int alto_vista);

    ControlsPanelView(const ControlsPanelView&) = delete;
    ControlsPanelView& operator=(const ControlsPanelView&) = delete;
};

#endif
