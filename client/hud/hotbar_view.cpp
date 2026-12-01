#include "hotbar_view.h"

#include <algorithm>
#include <string>

#include "hud_style.h"

namespace {

constexpr int MARGEN_ICONO = 6;
const SDL_Color BLANCO{255, 255, 255, 255};
const SDL_Color GRIS_CLARO{190, 190, 190, 255};

}  // namespace

HotbarView::HotbarView(SDL2pp::Renderer& renderer, int ancho_vista, int alto_vista):
        renderer(renderer),
        ancho_vista(ancho_vista),
        alto_vista(alto_vista),
        texto(renderer, TAM_TEXTO),
        texto_nombre(renderer, TAM_NOMBRE),
        iconos(renderer) {}

SDL2pp::Rect HotbarView::slot_rect(size_t index) const {
    const int cantidad = static_cast<int>(INVENTORY_SLOTS);
    const int ancho_total = cantidad * TAM_SLOT + (cantidad - 1) * SEPARACION_SLOTS;
    const int x0 = (ancho_vista - ancho_total) / 2;
    const int y = alto_vista - TAM_SLOT - MARGEN_BARRA;
    return SDL2pp::Rect(x0 + static_cast<int>(index) * (TAM_SLOT + SEPARACION_SLOTS), y, TAM_SLOT,
                        TAM_SLOT);
}

std::optional<size_t> HotbarView::slot_at(int x, int y) const {
    // (x, y) ya viene en la vista lógica: con SetLogicalSize, SDL convierte las
    // coordenadas de los eventos del mouse.
    for (size_t i = 0; i < INVENTORY_SLOTS; ++i) {
        const SDL2pp::Rect rect = slot_rect(i);
        const bool dentro_x = x >= rect.x && x < rect.x + rect.w;
        const bool dentro_y = y >= rect.y && y < rect.y + rect.h;
        if (dentro_x && dentro_y) {
            return i;
        }
    }
    return std::nullopt;
}

void HotbarView::draw(const GameState& partida) {
    const Inventory& inventario = partida.get_inventory();
    for (size_t i = 0; i < inventario.size(); ++i) {
        const SDL2pp::Rect rect = slot_rect(i);
        const bool elegido = (i == partida.get_selected_slot());

        renderer.SetDrawColor(60, 48, 36, 235);
        renderer.FillRect(rect);
        if (elegido) {
            renderer.SetDrawColor(255, 220, 80, 255);
            renderer.DrawRect(rect);
            renderer.DrawRect(SDL2pp::Rect(rect.x + 1, rect.y + 1, rect.w - 2, rect.h - 2));
        } else {
            renderer.SetDrawColor(150, 120, 80, 255);
            renderer.DrawRect(rect);
        }

        iconos.draw(inventario[i],
                    SDL2pp::Rect(rect.x + MARGEN_ICONO, rect.y + MARGEN_ICONO,
                                 rect.w - 2 * MARGEN_ICONO, rect.h - 2 * MARGEN_ICONO));

        texto.draw(std::to_string(i + 1), rect.x + 3, rect.y + 1, GRIS_CLARO);

        if (inventario[i].quantity > 1) {
            const std::string cantidad = std::to_string(inventario[i].quantity);
            const SDL2pp::Point tam = texto.measure(cantidad);
            texto.draw(cantidad, rect.x + rect.w - tam.x - 3, rect.y + rect.h - tam.y - 1, BLANCO);
        }
    }

    const size_t elegido = partida.get_selected_slot();
    const Uint32 ahora = SDL_GetTicks();
    if (elegido < inventario.size()) {
        nombre_elegido.update(elegido, inventario[elegido], ahora);
    }
    draw_selected_name(nombre_elegido.text(ahora));
}

void HotbarView::draw_selected_name(const std::string& nombre) {
    if (nombre.empty()) {
        return;
    }
    constexpr int PADDING = 6;
    constexpr int SEPARACION = 6;  // Entre el cartel y la barra.
    const SDL2pp::Point tam = texto_nombre.measure(nombre);
    const int ancho = tam.x + 2 * PADDING;
    const int alto = tam.y + PADDING;
    const SDL2pp::Rect caja((ancho_vista - ancho) / 2, slot_rect(0).y - SEPARACION - alto, ancho,
                            alto);
    draw_hud_box(renderer, caja);
    texto_nombre.draw(nombre, caja.x + PADDING, caja.y + PADDING / 2, BLANCO);
}
