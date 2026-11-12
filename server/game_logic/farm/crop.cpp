#include "crop.h"

#include "../../server_error.h"
#include <algorithm>


Crop::Crop(const CropType type, const int growth_days, const int water_per_day, const int base_gold_price):
        type(type),
        water_per_day(water_per_day),
        time_from_last_water(0),
        base_gold_price(base_gold_price),
        crop_growth_days(growth_days),
        crop_age(0),
        accumulated_watering_delay(0) {}

void Crop::water() {
    if (needs_watering()) {
        time_from_last_water = 0;
    }
}

void Crop::add_time(const int time) {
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
    return is_ready_to_harvest();
}

CropType Crop::get_type() const {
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

int Crop::get_base_gold_price() const {
    return base_gold_price;
}
