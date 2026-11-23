#include "pumpkin.h"

Pumpkin::Pumpkin(): Pumpkin(CropRules{7, 1, 50}) {}

Pumpkin::Pumpkin(const CropRules& rules):
        Crop(CropType::PUMPKIN, rules.growth_days, rules.water_per_day, rules.base_gold_price) {}
