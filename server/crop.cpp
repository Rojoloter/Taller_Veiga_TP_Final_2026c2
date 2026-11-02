#include "crop.h"

#include "server_error.h"

Crop::Crop(int growth_time, int watering_interval) :
crop_growth_time(growth_time), watering_interval(watering_interval), crop_age(0), time_from_last_water(0) {
    if (growth_time <= 0 || watering_interval <= 0) {
        throw InvalidTimeError();
    }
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
    if (crop_age + time > crop_growth_time) {
        crop_age = crop_growth_time;
    } else {
        crop_age += time;
    }
    time_from_last_water += time;
}

bool Crop::needs_watering() const {
    return time_from_last_water >= watering_interval;
}

bool Crop::is_ready_to_harvest() const {
    return crop_age >= crop_growth_time;
}
