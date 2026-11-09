#ifndef CROP_H
#define CROP_H
#include "../../../common/crop_type.h"

class Crop {
    static constexpr int MINUTES_PER_DAY = 1200;
    static constexpr int MAX_TRACKED_MINUTES = 30 * MINUTES_PER_DAY; //Se pone un limite de 30 dias (en minutos) para que no siga sumando indefinidamente

    CropType type;
    int crop_growth_days;
    int water_per_day;
    int crop_age;
    int time_from_last_water;
    int base_gold_price;
    int accumulated_watering_delay;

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
    bool should_harvest_and_remove();

    CropType get_type() const;

    //Devuelve la demora total que se tuvo al regar el cultivo
    int get_watering_delay() const;

    //Devuelve la demora total desde que la planta estaba lista para ser cosechada, hasta su cosecha
    int get_harvest_delay() const;
};


#endif
