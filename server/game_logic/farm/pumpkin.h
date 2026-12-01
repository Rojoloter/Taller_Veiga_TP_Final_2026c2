#ifndef PUMPKIN_H
#define PUMPKIN_H

#include "crop.h"

class Pumpkin: public Crop {
public:
    Pumpkin();
    explicit Pumpkin(const CropRules& rules);
    explicit Pumpkin(const CropSaveData& data);
};

#endif
