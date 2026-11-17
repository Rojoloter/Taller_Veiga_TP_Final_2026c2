#ifndef POTATO_H
#define POTATO_H

#include "crop.h"

class Potato: public Crop {
    static constexpr int WATER_PER_DAY = 2;
    static constexpr int WATERING_TOLERANCE = MINUTES_PER_DAY / WATER_PER_DAY;

public:
    Potato();

    // Perdona hasta un intervalo de atraso acumulado
    int get_watering_delay() const override;
};

#endif
