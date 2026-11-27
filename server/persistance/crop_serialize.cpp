#include "crop_serialize.h"

#include "../server_error.h"

int CropSerializer::read_integer(const nlohmann::json& value) {
    if (!value.is_number_integer()) {
        throw InvalidCropError();
    }
    return value.get<int>();
}

nlohmann::json CropSerializer::to_json(const CropSaveData& data) {
    return {
        {"type", static_cast<int>(data.type)},
        {"crop_growth_days", data.crop_growth_days},
        {"water_per_day", data.water_per_day},
        {"base_gold_price", data.base_gold_price},
        {"crop_age", data.crop_age},
        {"time_from_last_water", data.time_from_last_water},
        {"accumulated_watering_delay", data.accumulated_watering_delay},
        {"regrow_days", data.regrow_days}
    };
}

CropSaveData CropSerializer::from_json(const nlohmann::json& json) {
    const int type = read_integer(json.at("type"));
    if (type < static_cast<int>(CropType::STRAWBERRY) ||
        type > static_cast<int>(CropType::PUMPKIN)) {
        throw InvalidCropError();
    }

    return CropSaveData{
        .type = static_cast<CropType>(type),
        .crop_growth_days = read_integer(json.at("crop_growth_days")),
        .water_per_day = read_integer(json.at("water_per_day")),
        .base_gold_price = read_integer(json.at("base_gold_price")),
        .crop_age = read_integer(json.at("crop_age")),
        .time_from_last_water = read_integer(json.at("time_from_last_water")),
        .accumulated_watering_delay = read_integer(json.at("accumulated_watering_delay")),
        .regrow_days = read_integer(json.at("regrow_days"))
    };
}
