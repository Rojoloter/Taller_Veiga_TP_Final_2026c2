#ifndef POTATO_H
#define POTATO_H

#include "crop.h"

class Potato: public Crop {
    // Cuánto atraso de riego perdona: un intervalo entre riegos.
    int watering_tolerance;

public:
    Potato();
    explicit Potato(const CropRules& rules);
    explicit Potato(const CropSaveData& data);

    // Perdona hasta un intervalo de atraso acumulado
    int get_watering_delay() const override;
};

#endif
