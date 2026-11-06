#ifndef CROP_H
#define CROP_H
#include "../../../common/crop_type.h"

class Crop {
    static constexpr int MINUTES_PER_DAY = 1200;

    CropType type;
    int crop_growth_days;
    int water_per_day;
    int crop_age;
    int time_from_last_water;
    int base_gold_price;

    // Metodo privado para asignar los valores del cultivo segun el tipo
    void configure_type();

public:
    explicit Crop(CropType type);

    // riega el cultivo
    void water();

    // Aumenta el contador de tiempo de edad y desde el ultimo riego, en minutos del juego
    void add_time(int time);

    // Avisa si el cultivo necesita ser regado
    bool needs_watering() const;

    // Avisa si está listo para ser cosechado
    bool is_ready_to_harvest() const;

    //Cosecha el cultivo e indica si se debe remover el cultivo
    bool harvest_and_remove();

    CropType get_type() const;
};


#endif
