#include "green_onion.h"

#include "../../../common/game/crop_type.h"
#include "../../server_error.h"

GreenOnion::GreenOnion(): GreenOnion(CropRules{2, 3, 12}) {}

GreenOnion::GreenOnion(const CropRules& rules):
        Crop(CropType::GREEN_ONION, rules.growth_days, rules.water_per_day, rules.base_gold_price) {
}

GreenOnion::GreenOnion(const CropSaveData& data): Crop(data) {
    if (data.type != CropType::GREEN_ONION) {
        throw InvalidCropError();
    }
}
