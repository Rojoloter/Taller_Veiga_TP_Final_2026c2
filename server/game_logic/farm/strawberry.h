#ifndef STRAWBERRY_H
#define STRAWBERRY_H

#include "crop.h"

class Strawberry: public Crop {
    int regrow_days;

public:
    Strawberry();
    explicit Strawberry(const CropRules& rules);
    explicit Strawberry(const CropSaveData& data);

    CropSaveData get_save_data() const override;

    // Reinicia el ciclo de producción y conserva la planta
    bool should_harvest_and_remove() override;
};

#endif
