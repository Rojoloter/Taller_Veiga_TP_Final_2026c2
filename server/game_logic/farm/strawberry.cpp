#include "strawberry.h"

#include "../../../common/game/crop_type.h"
#include "../../server_error.h"

Strawberry::Strawberry(): Strawberry(CropRules{4, 2, 25, 2}) {}

Strawberry::Strawberry(const CropRules& rules):
        Crop(CropType::STRAWBERRY, rules.growth_days, rules.water_per_day, rules.base_gold_price),
        regrow_days(rules.regrow_days) {}

Strawberry::Strawberry(const CropSaveData& data): Crop(data), regrow_days(data.regrow_days) {
    if (data.type != CropType::STRAWBERRY || regrow_days <= 0) {
        throw InvalidCropError();
    }
}

CropSaveData Strawberry::get_save_data() const {
    CropSaveData data = Crop::get_save_data();
    data.regrow_days = regrow_days;
    return data;
}

bool Strawberry::should_harvest_and_remove() {
    if (is_ready_to_harvest()) {
        crop_growth_days = regrow_days;
        crop_age = 0;
        accumulated_watering_delay = 0;
    }
    return false;
}
