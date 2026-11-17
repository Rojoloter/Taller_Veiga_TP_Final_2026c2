#include "potato.h"

#include <algorithm>

Potato::Potato(): Crop(CropType::POTATO, 3, WATER_PER_DAY, 18) {}

int Potato::get_watering_delay() const {
    return std::max(0, Crop::get_watering_delay() - WATERING_TOLERANCE);
}
