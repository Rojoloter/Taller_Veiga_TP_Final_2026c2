#ifndef CHEST_PANEL_VIEW_H
#define CHEST_PANEL_VIEW_H

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "../../game/game_state.h"
#include "../../render/text_renderer.h"
#include "../item_icon_painter.h"

#include "chest_panel.h"

// Dibuja el panel del cofre abierto: el título (con el nombre del objeto que
// está bajo el mouse), los 30 casilleros con sus íconos y cantidades, y el
// botón para cerrarlo.
class ChestPanelView {
    SDL2pp::Renderer& renderer;
    TextRenderer titulo;
    TextRenderer texto;
    ItemIconPainter iconos;

    void draw_close_button(const PanelRect& boton);

public:
    // SDL_ttf tiene que estar inicializado mientras viva (ver TextRenderer).
    explicit ChestPanelView(SDL2pp::Renderer& renderer);

    // Dibuja el panel si hay un cofre abierto. (mouse_x, mouse_y): dónde está
    // el mouse, en la vista lógica.
    void draw(const ChestPanel& panel, const GameState& partida, int mouse_x, int mouse_y);

    ChestPanelView(const ChestPanelView&) = delete;
    ChestPanelView& operator=(const ChestPanelView&) = delete;
};

#endif
