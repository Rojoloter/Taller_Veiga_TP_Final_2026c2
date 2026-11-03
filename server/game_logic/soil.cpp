#include "soil.h"

Soil::Soil(): is_treated(false) {}

void Soil::treat_soil() {
    is_treated = true;
}

void Soil::plant(Crop crop) {
    if (!planted_crop.has_value() && is_treated) {
        planted_crop = crop;
    }
}

void Soil::water() {
    if (planted_crop.has_value()) {
        planted_crop->water();
    }
}

void Soil::add_time(int time) {
    if (planted_crop.has_value()) {
        planted_crop->add_time(time);
    }
}

void Soil::harvest() {
    if (planted_crop.has_value() && planted_crop->is_ready_to_harvest()) {
        planted_crop.reset();
    }
}

bool Soil::is_soil_treated() const {
    return is_treated;
}

bool Soil::has_crop() const {
    return planted_crop.has_value();
}

bool Soil::needs_watering() const {
    if (planted_crop.has_value()) {
        return planted_crop->needs_watering();
    }
    return false;
}

bool Soil::is_ready_to_harvest() const {
    if (planted_crop.has_value()) {
        return planted_crop->is_ready_to_harvest();
    }
    return false;
}
