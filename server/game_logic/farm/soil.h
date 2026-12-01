#ifndef SOIL_H
#define SOIL_H
#include <memory>
#include <optional>

#include "../../../common/game/crop_type.h"
#include "../../persistance/soil_save_data.h"

#include "crop.h"
#include "crop_quality.h"

struct HarvestedCrop {
    CropType type;
    CropQuality quality;
    int crop_base_gold_price;

    int get_sell_price() const;
};

class Soil {
    bool is_treated;
    std::unique_ptr<Crop> planted_crop;

    // Calcula la calidad de su cultivo
    CropQuality calculate_quality(double random_mult) const;

public:
    Soil();

    // Restaura la tierra y su cultivo desde el estado guardado
    explicit Soil(const SoilSaveData& data);

    SoilSaveData get_save_data() const;

    // Trata la tierra para poder plantar en ella
    void treat_soil();

    // Planta un cultivo en la tierra
    void plant(std::unique_ptr<Crop> crop);

    // Riega el cultivo presente en la tierra
    void water();

    // Avanza el tiempo
    void add_time(int time);

    // Cosecha el cultivo
    std::optional<HarvestedCrop> harvest(double random_mult);

    // Avisa si la tierra ya está tratada
    bool is_soil_treated() const;

    // Avisa si la tierra ya tiene un cultivo
    bool has_crop() const;

    // Avisa si el cultivo (en caso de tener) necesita riego
    bool needs_watering() const;

    // Avisa si el cultivo (en caso de tener) ya está listo para ser cosechado
    bool is_ready_to_harvest() const;

    // El tipo de cultivo plantado, o nullopt si no hay ninguno.
    std::optional<CropType> get_crop_type() const;
};


#endif
