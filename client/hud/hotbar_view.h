#ifndef HOTBAR_VIEW_H
#define HOTBAR_VIEW_H

#include <cstddef>
#include <optional>
#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "../../common/messages/types.h"
#include "../game/game_state.h"
#include "../render/text_renderer.h"

#include "item_icon_painter.h"
#include "selected_item_label.h"

// Barra de inventario, abajo en el centro: un slot por objeto con su ícono,
// su número (la tecla que lo elige) y la cantidad. El slot elegido se resalta,
// y al elegirlo aparece un momento su nombre arriba de la barra.
class HotbarView {
    static constexpr int TAM_TEXTO = 10;
    static constexpr int TAM_NOMBRE = 13;

    SDL2pp::Renderer& renderer;
    int ancho_vista;
    int alto_vista;
    TextRenderer texto;
    TextRenderer texto_nombre;
    SelectedItemLabel nombre_elegido;
    ItemIconPainter iconos;

    // Posición en pantalla del slot `index`.
    SDL2pp::Rect slot_rect(size_t index) const;
    // El nombre del objeto elegido, centrado arriba de la barra.
    void draw_selected_name(const std::string& nombre);

public:
    static constexpr int TAM_SLOT = 40;
    static constexpr int SEPARACION_SLOTS = 4;
    static constexpr int MARGEN_BARRA = 8;

    // SDL_ttf tiene que estar inicializado mientras viva (ver TextRenderer).
    HotbarView(SDL2pp::Renderer& renderer, int ancho_vista, int alto_vista);

    // El slot en ese punto de la vista lógica (las coordenadas de los eventos
    // del mouse), o nullopt si no hay ninguno.
    std::optional<size_t> slot_at(int x, int y) const;

    void draw(const GameState& partida);

    HotbarView(const HotbarView&) = delete;
    HotbarView& operator=(const HotbarView&) = delete;
};

#endif
