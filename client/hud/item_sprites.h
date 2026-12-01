#ifndef ITEM_SPRITES_H
#define ITEM_SPRITES_H

#include <optional>

#include "../../common/messages/types.h"
#include "../render/map_sprites.h"

// Dónde está el ícono de cada objeto del inventario (archivo y recorte). Los
// cultivos tienen un ícono por calidad: el mismo producto con la estrella
// plateada, dorada o violeta, o con el contorno blanco.
//
// nullopt: no hay sprite en los assets (NONE, y la regadera, que GameView
// dibuja a mano).
std::optional<SpriteRef> item_sprite_ref(ItemType tipo, ItemQuality calidad);

#endif
