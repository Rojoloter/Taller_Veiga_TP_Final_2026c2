#ifndef CROP_FACTORY_H
#define CROP_FACTORY_H

#include <memory>

#include "../../../common/game/crop_type.h"

#include "crop.h"

// Crea un cultivo recién plantado del tipo pedido, con sus reglas por defecto.
std::unique_ptr<Crop> make_crop(CropType type);

// Crea un cultivo recién plantado del tipo pedido, con las reglas dadas (las
// de server.toml).
std::unique_ptr<Crop> make_crop(CropType type, const CropRules& rules);

#endif
