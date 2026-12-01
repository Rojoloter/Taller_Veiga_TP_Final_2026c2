#include "pumpkin.h"

#include "../../../common/game/crop_type.h"
#include "../../server_error.h"

Pumpkin::Pumpkin(): Pumpkin(CropRules{7, 1, 50}) {}

Pumpkin::Pumpkin(const CropRules& rules):
        Crop(CropType::PUMPKIN, rules.growth_days, rules.water_per_day, rules.base_gold_price) {}

Pumpkin::Pumpkin(const CropSaveData& data): Crop(data) {
    if (data.type != CropType::PUMPKIN) {
        throw InvalidCropError();
    }
}
