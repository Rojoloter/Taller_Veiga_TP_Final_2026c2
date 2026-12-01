#include "potato.h"

#include <algorithm>

#include "../../../common/game/crop_type.h"
#include "../../server_error.h"

Potato::Potato(): Potato(CropRules{3, 2, 18}) {}

Potato::Potato(const CropRules& rules):
        Crop(CropType::POTATO, rules.growth_days, rules.water_per_day, rules.base_gold_price),
        watering_tolerance(MINUTES_PER_DAY / rules.water_per_day) {}

Potato::Potato(const CropSaveData& data):
        Crop(data), watering_tolerance(MINUTES_PER_DAY / data.water_per_day) {
    if (data.type != CropType::POTATO) {
        throw InvalidCropError();
    }
}

int Potato::get_watering_delay() const {
    return std::max(0, Crop::get_watering_delay() - watering_tolerance);
}
