#include "crop.h"

#include "../../server_error.h"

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
type(type), crop_age(0), time_from_last_water(0) {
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
    const int growth_minutes = crop_growth_days * MINUTES_PER_DAY;
    const int remaining_minutes = growth_minutes - crop_age;
    if (time >= remaining_minutes) {
        crop_age = growth_minutes;
    } else {
        crop_age += time;
    }
    const int watering_interval = MINUTES_PER_DAY / water_per_day;
    const int remaining_to_water = watering_interval - time_from_last_water;
    if (time >= remaining_to_water) {
        time_from_last_water = watering_interval;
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

bool Crop::harvest_and_remove() {
    if (!is_ready_to_harvest()) {
        return false;
    }
    if (type == CropType::STRAWBERRY) {
        crop_growth_days = 2;
        crop_age = 0;
        return false;
    }
    return true;
}

CropType Crop::get_type() const{
    return type;
}
