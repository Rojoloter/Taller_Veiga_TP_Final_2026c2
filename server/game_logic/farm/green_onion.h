#ifndef GREEN_ONION_H
#define GREEN_ONION_H

#include "crop.h"

class GreenOnion: public Crop {
public:
    GreenOnion();
    explicit GreenOnion(const CropRules& rules);
    explicit GreenOnion(const CropSaveData& data);
};

#endif
