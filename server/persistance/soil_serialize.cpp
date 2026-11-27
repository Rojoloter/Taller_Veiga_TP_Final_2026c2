#include "soil_serialize.h"

#include "crop_serialize.h"

nlohmann::json SoilSerializer::to_json(const SoilSaveData& data) {
    nlohmann::json crop = nullptr;

    if (data.planted_crop.has_value()) {
        crop = CropSerializer::to_json(data.planted_crop.value());
    }

    return {
        {"is_treated", data.is_treated},
        {"planted_crop", crop}
    };
}

SoilSaveData SoilSerializer::from_json(const nlohmann::json& json) {
    SoilSaveData data{
        .is_treated = json.at("is_treated").get<bool>(),
        .planted_crop = std::nullopt
    };

    const auto& crop = json.at("planted_crop");
    if (!crop.is_null()) {
        data.planted_crop = CropSerializer::from_json(crop);
    }

    return data;
}
