#include "chest_panel_view.h"

#include <cctype>
#include <optional>
#include <string>

#include "../../../common/game/item_names.h"
#include "../../../common/messages/types.h"

namespace {

constexpr int TAM_TITULO = 14;
constexpr int TAM_TEXTO = 10;
constexpr int MARGEN_ICONO = 5;

// Los colores de la barra de inventario y del cartel de fin del día.
const SDL_Color COLOR_TITULO{240, 234, 214, 255};
const SDL_Color COLOR_OBJETO{255, 214, 102, 255};
const SDL_Color BLANCO{255, 255, 255, 255};
const SDL_Color FONDO_PANEL{58, 42, 30, 235};
const SDL_Color BORDE_PANEL{196, 150, 94, 255};
const SDL_Color FONDO_SLOT{60, 48, 36, 235};
const SDL_Color BORDE_SLOT{150, 120, 80, 255};
const SDL_Color SLOT_BAJO_MOUSE{255, 220, 80, 255};

SDL2pp::Rect to_rect(const PanelRect& r) { return SDL2pp::Rect(r.x, r.y, r.ancho, r.alto); }

void set_color(SDL2pp::Renderer& renderer, const SDL_Color& c) {
    renderer.SetDrawColor(c.r, c.g, c.b, c.a);
}

}  // namespace

ChestPanelView::ChestPanelView(SDL2pp::Renderer& renderer):
        renderer(renderer),
        titulo(renderer, TAM_TITULO),
        texto(renderer, TAM_TEXTO),
        iconos(renderer) {}

void ChestPanelView::draw(const ChestPanel& panel, const GameState& partida, int mouse_x,
                          int mouse_y) {
    const std::optional<ChestContents>& cofre = partida.get_open_chest();
    if (!cofre) {
        return;
    }
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    const PanelRect& caja = panel.get_panel();
    set_color(renderer, FONDO_PANEL);
    renderer.FillRect(to_rect(caja));
    set_color(renderer, BORDE_PANEL);
    renderer.DrawRect(to_rect(caja));

    // El título y, al lado, qué hay en el casillero bajo el mouse.
    const int x_titulo = caja.x + ChestPanel::PADDING;
    const int y_titulo = caja.y + ChestPanel::PADDING / 2;
    titulo.draw("Cofre", x_titulo, y_titulo, COLOR_TITULO);
    if (const std::optional<size_t> bajo_mouse = panel.slot_at(mouse_x, mouse_y)) {
        const InventorySlot& slot = (*cofre)[*bajo_mouse];
        std::string nombre = describe_items(slot.item, slot.quantity, slot.quality);
        if (!nombre.empty()) {
            nombre[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(nombre[0])));
            titulo.draw(nombre, x_titulo + titulo.measure("Cofre").x + 16, y_titulo, COLOR_OBJETO);
        }
    }

    for (size_t i = 0; i < cofre->size(); ++i) {
        const PanelRect lugar = panel.slot_rect(i);
        set_color(renderer, FONDO_SLOT);
        renderer.FillRect(to_rect(lugar));
        set_color(renderer, lugar.contains(mouse_x, mouse_y) ? SLOT_BAJO_MOUSE : BORDE_SLOT);
        renderer.DrawRect(to_rect(lugar));

        const InventorySlot& slot = (*cofre)[i];
        iconos.draw(slot,
                    SDL2pp::Rect(lugar.x + MARGEN_ICONO, lugar.y + MARGEN_ICONO,
                                 lugar.ancho - 2 * MARGEN_ICONO, lugar.alto - 2 * MARGEN_ICONO));
        if (slot.quantity > 1) {
            const std::string cantidad = std::to_string(slot.quantity);
            const SDL2pp::Point tam = texto.measure(cantidad);
            texto.draw(cantidad, lugar.x + lugar.ancho - tam.x - 3,
                       lugar.y + lugar.alto - tam.y - 1, BLANCO);
        }
    }

    draw_close_button(panel.get_close_button());
    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
}

void ChestPanelView::draw_close_button(const PanelRect& boton) {
    set_color(renderer, FONDO_SLOT);
    renderer.FillRect(to_rect(boton));
    set_color(renderer, BORDE_PANEL);
    renderer.DrawRect(to_rect(boton));
    // Una cruz con dos diagonales gruesas.
    set_color(renderer, COLOR_TITULO);
    for (int grosor = 0; grosor < 2; ++grosor) {
        renderer.DrawLine(boton.x + 4 + grosor, boton.y + 4, boton.x + boton.ancho - 5 + grosor,
                          boton.y + boton.alto - 5);
        renderer.DrawLine(boton.x + boton.ancho - 5 + grosor, boton.y + 4, boton.x + 4 + grosor,
                          boton.y + boton.alto - 5);
    }
}
