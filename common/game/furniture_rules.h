#ifndef FURNITURE_RULES_H
#define FURNITURE_RULES_H

#include <cstdint>

#include "../messages/types.h"

// Reglas de los muebles, compartidas: el server valida con ellas y el cliente dibuja con ellas

struct FurnitureSize {
    uint8_t width;
    uint8_t height;
};

bool is_furniture(ItemType type);

FurnitureSize furniture_size(ItemType type);

bool is_walkable_furniture(ItemType type);

bool allowed_outside(ItemType type);

#endif
