#ifndef EDITOR_SPRITES_H
#define EDITOR_SPRITES_H

#include <QPixmap>

#include "../common/map/map.h"

// Sprites de assets/, ya recortados y escalados al tamaño pedido.
// Devuelven un QPixmap nulo si el sprite no existe, para que quien dibuja use un color de
// reemplazo.
QPixmap ground_sprite(GroundType type, int size);
QPixmap object_sprite(ObjectType type, int width, int height);

#endif
