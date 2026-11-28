#ifndef ITEM_NAMES_H
#define ITEM_NAMES_H

#include <string>

#include "../messages/types.h"

// Cómo se llama cada objeto para mostrárselo al jugador (en el chat y en los
// carteles). No son los nombres de los comandos del mercado ("orbe_oro"):
// esos están en server/market.cpp.

// El nombre en minúscula, para usar dentro de una frase ("semillas de papa").
// Vacío para NONE.
std::string item_display_name(ItemType tipo);

// El objeto con su calidad (si tiene símbolo) y la cantidad (si es más de
// uno): "papa (excelente) x3", "cofre".
std::string describe_items(ItemType tipo, int cantidad, ItemQuality calidad);

#endif
