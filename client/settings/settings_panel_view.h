#ifndef SETTINGS_PANEL_VIEW_H
#define SETTINGS_PANEL_VIEW_H

#include <string>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "../render/text_renderer.h"

#include "settings_panel.h"

// Dibuja el SettingsPanel encima del juego: oscurece la pantalla y muestra el
// panel con sus sliders y botones.
class SettingsPanelView {
    SDL2pp::Renderer& renderer;
    TextRenderer titulo;
    TextRenderer texto;

    void draw_box(const PanelRect& caja, const SDL_Color& relleno, const SDL_Color& borde);
    void draw_slider(const std::string& nombre, const PanelRect& slider, int volumen);
    void draw_button(const std::string& etiqueta, const PanelRect& boton);

public:
    // SDL_ttf tiene que estar inicializado mientras viva (ver TextRenderer).
    explicit SettingsPanelView(SDL2pp::Renderer& renderer);

    // Dibuja el panel si está abierto.
    void draw(const SettingsPanel& panel, int ancho_vista, int alto_vista);

    SettingsPanelView(const SettingsPanelView&) = delete;
    SettingsPanelView& operator=(const SettingsPanelView&) = delete;
};

#endif
