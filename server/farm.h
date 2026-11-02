#ifndef  FARM_H
#define FARM_H
#include <vector>

#include "soil.h"


class Farm {
    int width;
    int height;
    std::vector<std::vector<Soil>> soil_blocks;

    void check_valid_coordinates(int x, int y) const;

public:
    Farm(int width, int height);

    //Trata un bloque de tierra para permitir su cultivo
    void treat_soil_block(int x, int y);

    //Planta un cultivo en un bloque de tierra determinado
    void plant_crop(int x, int y, Crop crop);

    //Riega el cultivo de un bloque de tierra
    void water_soil_block(int x, int y);

    //Cosecha el cultivo de un bloque de tierra
    void harvest_soil_block(int x, int y);

    //Avanza el tiempo para todos los bloques de tierra
    void add_time(int time);

    //Avisa si el bloque de tierra (x, y) está tratado
    bool is_soil_treated(int x, int y) const;

    //Avisa si el bloque de tierra (x, y) tiene un cultivo
    bool has_crop(int x, int y) const;

    //Avisa si el bloque de tierra (x, y) necesita agua (en caso de tener cultivo)
    bool needs_watering(int x, int y) const;

    //Avisa si el bloque de tierra (x, y) ya puede ser cosechado (en caso de tener cultivo)
    bool is_ready_to_harvest(int x, int y) const;

    // Deshabilito copia
    Farm(const Farm&) = delete;
    Farm& operator=(const Farm&) = delete;
};


#endif
