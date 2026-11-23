#include "strawberry.h"

Strawberry::Strawberry(): Strawberry(CropRules{4, 2, 25, 2}) {}

Strawberry::Strawberry(const CropRules& rules):
        Crop(CropType::STRAWBERRY, rules.growth_days, rules.water_per_day, rules.base_gold_price),
        regrow_days(rules.regrow_days) {}

bool Strawberry::should_harvest_and_remove() {
    if (is_ready_to_harvest()) {
        crop_growth_days = regrow_days;
        crop_age = 0;
        accumulated_watering_delay = 0;
    }
    return false;
}
