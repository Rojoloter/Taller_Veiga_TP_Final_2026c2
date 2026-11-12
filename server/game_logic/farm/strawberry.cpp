#include "strawberry.h"

Strawberry::Strawberry():
        Crop(CropType::STRAWBERRY, 4, 2, 25) {}

bool Strawberry::should_harvest_and_remove() {
    if (is_ready_to_harvest()) {
        crop_growth_days = 2;
        crop_age = 0;
        accumulated_watering_delay = 0;
    }
    return false;
}