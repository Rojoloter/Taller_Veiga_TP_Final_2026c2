#include "soil.h"

#include "../../server_error.h"
#include <utility>

Soil::Soil(): is_treated(false) {}

CropQuality Soil::calculate_quality() const {
    if (planted_crop == nullptr) {
        throw InvalidCropError();
    }
    const int total_delay = planted_crop->get_harvest_delay() + planted_crop->get_watering_delay();
    if (total_delay <= 20) {
        return CropQuality::PERFECT;
    }
    if (total_delay <= 60) {
        return CropQuality::INCREDIBLE;
    }
    if (total_delay <= 120) {
        return CropQuality::EXCELLENT;
    }
    if (total_delay <= 240) {
        return CropQuality::GOOD;
    }
    return CropQuality::BASE;
}

void Soil::treat_soil() {
    is_treated = true;
}

void Soil::plant(std::unique_ptr<Crop> crop) {
    if (!planted_crop && is_treated) {
        planted_crop = std::move(crop);
    }
}

void Soil::water() {
    if (planted_crop != nullptr) {
        planted_crop->water();
    }
}

void Soil::add_time(const int time) {
    if (planted_crop != nullptr) {
        planted_crop->add_time(time);
    }
}

std::optional<HarvestedCrop> Soil::harvest() {
    if (planted_crop != nullptr && planted_crop->is_ready_to_harvest()) {
        const CropType crop = planted_crop->get_type();
        const CropQuality quality = calculate_quality();
        if (planted_crop->should_harvest_and_remove()) {
            planted_crop.reset();
        }
        return HarvestedCrop{crop, quality};
    }
    return std::nullopt;

}

bool Soil::is_soil_treated() const {
    return is_treated;
}

bool Soil::has_crop() const {
    return planted_crop != nullptr;
}

bool Soil::needs_watering() const {
    if (planted_crop != nullptr) {
        return planted_crop->needs_watering();
    }
    return false;
}

bool Soil::is_ready_to_harvest() const {
    if (planted_crop != nullptr) {
        return planted_crop->is_ready_to_harvest();
    }
    return false;
}
