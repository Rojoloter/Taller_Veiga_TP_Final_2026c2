#include "item_icon_painter.h"

#include <algorithm>
#include <optional>

#include "item_sprites.h"

ItemIconPainter::ItemIconPainter(SDL2pp::Renderer& renderer):
        renderer(renderer), texturas(renderer) {}

void ItemIconPainter::draw(const InventorySlot& slot, const SDL2pp::Rect& area) {
    if (slot.item == ItemType::NONE) {
        return;
    }
    if (slot.item == ItemType::WATERING_CAN) {
        draw_watering_can(area);
        return;
    }

    const std::optional<SpriteRef> sprite = item_sprite_ref(slot.item, slot.quality);
    if (!sprite) {
        return;
    }
    SDL2pp::Texture& textura = texturas.get(sprite->archivo);
    // Ancho 0: el ícono es la imagen entera.
    const SDL2pp::Rect origen =
            sprite->ancho == 0 ? SDL2pp::Rect(0, 0, textura.GetWidth(), textura.GetHeight()) :
                                 SDL2pp::Rect(sprite->x, sprite->y, sprite->ancho, sprite->alto);

    // Lo más grande que entre en el slot sin deformarse.
    const float escala = std::min(static_cast<float>(area.w) / static_cast<float>(origen.w),
                                  static_cast<float>(area.h) / static_cast<float>(origen.h));
    const int ancho = static_cast<int>(static_cast<float>(origen.w) * escala);
    const int alto = static_cast<int>(static_cast<float>(origen.h) * escala);
    renderer.Copy(
            textura, origen,
            SDL2pp::Rect(area.x + (area.w - ancho) / 2, area.y + (area.h - alto) / 2, ancho, alto));
}

void ItemIconPainter::draw_watering_can(const SDL2pp::Rect& area) {
    renderer.SetDrawColor(80, 140, 220, 255);
    renderer.FillRect(SDL2pp::Rect(area.x + 3, area.y + 10, 16, 14));
    renderer.FillRect(SDL2pp::Rect(area.x + 19, area.y + 14, 4, 3));
    renderer.FillRect(SDL2pp::Rect(area.x + 22, area.y + 10, 4, 5));
    renderer.SetDrawColor(140, 190, 250, 255);
    renderer.FillRect(SDL2pp::Rect(area.x + 3, area.y + 10, 16, 3));
    renderer.SetDrawColor(170, 170, 170, 255);
    renderer.DrawRect(SDL2pp::Rect(area.x + 5, area.y + 4, 12, 7));
}
