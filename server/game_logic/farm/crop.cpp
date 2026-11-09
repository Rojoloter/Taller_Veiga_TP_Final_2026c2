#include "crop.h"

#include "../../server_error.h"
#include <algorithm>

void Crop::configure_type() {
    switch (type) {
        case CropType::GREEN_ONION: {
            water_per_day = 3;
            crop_growth_days = 2;
            base_gold_price = 12;
            break;
        }
        case CropType::POTATO: {
            water_per_day = 2; //TODO: Tolera saltar algun riego
            crop_growth_days = 3;
            base_gold_price = 18;
            break;
        }
        case CropType::PUMPKIN: {
            water_per_day = 1;
            crop_growth_days = 7;
            base_gold_price = 50;
            break;
        }
        case CropType::STRAWBERRY: {
            water_per_day = 2;
            crop_growth_days = 4;
            base_gold_price = 25;
            break;
        }
        default:
            throw InvalidCropError();
    }
}

Crop::Crop(CropType type) :
type(type), crop_age(0), time_from_last_water(0), accumulated_watering_delay(0) {
    configure_type();
}

void Crop::water() {
    if (needs_watering()) {
        time_from_last_water = 0;
    }
}

void Crop::add_time(int time) {
    if (time < 0) {
        throw InvalidTimeError();
    }
    const int interval = MINUTES_PER_DAY / water_per_day;
    int delay = time;
    if (!needs_watering()) {
        delay = std::max(0, time - (interval - time_from_last_water));
    }
    accumulated_watering_delay +=
        std::min(delay, MAX_TRACKED_MINUTES - accumulated_watering_delay);

    if (time >= MAX_TRACKED_MINUTES - crop_age) {
        crop_age = MAX_TRACKED_MINUTES;
    } else {
        crop_age += time;
    }
    if (time >= MAX_TRACKED_MINUTES - time_from_last_water) {
        time_from_last_water = MAX_TRACKED_MINUTES;
    } else {
        time_from_last_water += time;
    }
}

bool Crop::needs_watering() const {
    return time_from_last_water >= MINUTES_PER_DAY / water_per_day;
}

bool Crop::is_ready_to_harvest() const {
    return crop_age >= crop_growth_days * MINUTES_PER_DAY;
}

bool Crop::should_harvest_and_remove() {
    if (!is_ready_to_harvest()) {
        return false;
    }
    if (type == CropType::STRAWBERRY) {
        crop_growth_days = 2;
        crop_age = 0;
        accumulated_watering_delay = 0;
        return false;
    }
    return true;
}

CropType Crop::get_type() const{
    return type;
}

int Crop::get_watering_delay() const {
    return accumulated_watering_delay;
}

int Crop::get_harvest_delay() const {
    if (!is_ready_to_harvest()) {
        return 0;
    }
    return crop_age - crop_growth_days * MINUTES_PER_DAY;
}
