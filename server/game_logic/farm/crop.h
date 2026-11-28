#ifndef CROP_H
#define CROP_H
#include "../../../common/game/crop_type.h"
#include "../../persistance/crop_save_data.h"

// Las reglas de un tipo de cultivo (salen de server.toml).
struct CropRules {
    int growth_days;      // Días hasta que se puede cosechar.
    int water_per_day;    // Cuántas veces hay que regarlo por día.
    int base_gold_price;  // Precio de venta con calidad base.
    int regrow_days = 0;  // Si vuelve a dar después de cosecharlo, en cuántos días (0: no).
};

class Crop {
    CropType type;
    int water_per_day;
    int time_from_last_water;
    int base_gold_price;

protected:
    static constexpr int MINUTES_PER_DAY = 1200;
    static constexpr int MAX_TRACKED_MINUTES =
            30 * MINUTES_PER_DAY;  // Se pone un limite de 30 dias (en minutos) para que no siga
                                   // sumando indefinidamente

    int crop_growth_days;
    int crop_age;
    int accumulated_watering_delay;

    Crop(CropType type, int growth_days, int water_per_day, int base_gold_price);

    // Restaura un cultivo desde sus datos guardados
    explicit Crop(const CropSaveData& data);

    // Habilito movimiento desde las clases hijas
    Crop(Crop&&) noexcept = default;
    Crop& operator=(Crop&&) noexcept = default;

public:
    // riega el cultivo si necesita agua
    void water();

    // Aumenta el contador de tiempo de edad y desde el ultimo riego, en minutos del juego
    void add_time(int time);

    // Avisa si el cultivo necesita ser regado
    bool needs_watering() const;

    // Avisa si está listo para ser cosechado
    bool is_ready_to_harvest() const;

    // Cosecha el cultivo e indica si se debe remover el cultivo
    virtual bool should_harvest_and_remove();

    CropType get_type() const;

    // Devuelve el atraso de riego que afecta a la calidad
    virtual int get_watering_delay() const;

    // Devuelve la demora total desde que la planta estaba lista para ser cosechada, hasta su
    // cosecha
    int get_harvest_delay() const;

    int get_base_gold_price() const;

    // Devuelve una copia del estado del cultivo para guardarlo
    virtual CropSaveData get_save_data() const;

    // Deshabilito copia
    Crop(const Crop&) = delete;
    Crop& operator=(const Crop&) = delete;

    // Destructor
    virtual ~Crop() = default;
};


#endif
