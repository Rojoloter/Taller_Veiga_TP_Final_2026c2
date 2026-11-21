#ifndef  FARM_H
#define FARM_H
#include <vector>

#include "chicken.h"
#include "cow.h"
#include "soil.h"
#include <random>

#include "animal_product.h"


class Farm {
    static constexpr int MAX_COWS_ALLOWED = 5;
    static constexpr int MAX_CHICKENS_ALLOWED = 10;

    int width;
    int height;
    std::vector<std::vector<Soil>> soil_blocks;
    std::vector<Chicken> chickens;
    std::vector<Cow> cows;

    void check_valid_coordinates(int x, int y) const;

public:
    Farm(int width, int height);

    //Trata un bloque de tierra para permitir su cultivo
    void treat_soil_block(int x, int y);

    //Planta un cultivo en un bloque de tierra determinado
    void plant_crop(int x, int y, std::unique_ptr<Crop> crop);

    //Riega el cultivo de un bloque de tierra
    void water_soil_block(int x, int y);

    //Cosecha el cultivo de un bloque de tierra
    std::optional<HarvestedCrop> harvest_soil_block(int x, int y, std::mt19937& generator);

    //Avanza el tiempo para todos los bloques de tierra y animales
    void add_time(int time);

    //Avisa si el bloque de tierra (x, y) está tratado
    bool is_soil_treated(int x, int y) const;

    //Avisa si el bloque de tierra (x, y) tiene un cultivo
    bool has_crop(int x, int y) const;

    //Avisa si el bloque de tierra (x, y) necesita agua (en caso de tener cultivo)
    bool needs_watering(int x, int y) const;

    //Avisa si el bloque de tierra (x, y) ya puede ser cosechado (en caso de tener cultivo)
    bool is_ready_to_harvest(int x, int y) const;

    //Si hay lugar en la granja, agrega una vaca
    void add_cow();

    //Si hay lugar en la granja, agregar una gallina
    void add_chicken();

    //Devuelve la cantidad de huevos que hay disponibles de cierta gallina
    int get_available_eggs(uint8_t index) const;

    //Retira todos los huevos disponibles y devuelve la cantidad retirada de cierta gallina
    AnimalProduct collect_chicken_eggs(uint8_t index);

    //Avisa si cierta vaca ya se puede ordeñar
    bool is_cow_ready_to_milk(uint8_t index) const;

    //Retira la leche disponible (0 o 1) y ordeña cierta vaca
    AnimalProduct collect_cow_milk(uint8_t index);

    //Retira la vaca de un indice específico de la granja
    void remove_cow(int index);

    //Retira la gallina de un indice específico de la granja
    void remove_chicken(int index);

    //Indica si hay espacio suficiente para agregar una vaca
    bool can_add_cow() const;

    //Indica si hay espacio suficiente para agregar una gallina
    bool can_add_chicken() const;

    //Tamaño de la granja, en baldosas
    int get_width() const;
    int get_height() const;

    //Devuelve el tipo de cultivo del bloque, o nullopt si no hay ninguno
    std::optional<CropType> get_crop_type(int x, int y) const;

    //Cantidad de vacas y gallinas que hay en la granja
    int get_cow_count() const;
    int get_chicken_count() const;

    // Deshabilito copia
    Farm(const Farm&) = delete;
    Farm& operator=(const Farm&) = delete;
};


#endif
