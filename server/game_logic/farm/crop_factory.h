#ifndef CROP_FACTORY_H
#define CROP_FACTORY_H

#include <memory>

#include "../../../common/crop_type.h"
#include "crop.h"

// Crea un cultivo recién plantado del tipo pedido.
std::unique_ptr<Crop> make_crop(CropType type);

#endif
