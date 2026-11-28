#ifndef ITEM_ICON_PAINTER_H
#define ITEM_ICON_PAINTER_H

#include <SDL2pp/SDL2pp.hh>

#include "../../common/messages/types.h"
#include "../render/texture_cache.h"

// Dibuja el ícono de un objeto del inventario dentro de un casillero. Lo usan
// la barra de inventario y el panel del cofre, así se ven igual.
class ItemIconPainter {
    SDL2pp::Renderer& renderer;
    // Íconos de los objetos, cargados la primera vez que aparecen.
    TextureCache texturas;

    // No hay ícono de regadera en los assets: se dibuja con rectángulos.
    void draw_watering_can(const SDL2pp::Rect& area);

public:
    explicit ItemIconPainter(SDL2pp::Renderer& renderer);

    // El ícono, lo más grande que entre en `area` sin deformarse. Un
    // casillero vacío no dibuja nada.
    void draw(const InventorySlot& slot, const SDL2pp::Rect& area);

    ItemIconPainter(const ItemIconPainter&) = delete;
    ItemIconPainter& operator=(const ItemIconPainter&) = delete;
};

#endif
