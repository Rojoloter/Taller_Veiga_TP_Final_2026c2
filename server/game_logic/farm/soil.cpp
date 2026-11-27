#include "soil.h"

#include <utility>

#include "../../server_error.h"
#include "green_onion.h"
#include "potato.h"
#include "pumpkin.h"
#include "strawberry.h"

Soil::Soil(): is_treated(false) {}

Soil::Soil(const SoilSaveData& data): is_treated(data.is_treated) {
    if (!data.planted_crop.has_value()) {
        return;
    }

    if (!is_treated) {
        throw InvalidCropError();
    }

    const CropSaveData& crop = data.planted_crop.value();
    switch (crop.type) {
        case CropType::STRAWBERRY:
            planted_crop = std::make_unique<Strawberry>(crop);
            break;
        case CropType::GREEN_ONION:
            planted_crop = std::make_unique<GreenOnion>(crop);
            break;
        case CropType::POTATO:
            planted_crop = std::make_unique<Potato>(crop);
            break;
        case CropType::PUMPKIN:
            planted_crop = std::make_unique<Pumpkin>(crop);
            break;
        default:
            throw InvalidCropError();
    }
}

SoilSaveData Soil::get_save_data() const {
    SoilSaveData data{
        .is_treated = is_treated,
        .planted_crop = std::nullopt
    };

    if (planted_crop != nullptr) {
        data.planted_crop = planted_crop->get_save_data();
    }

    return data;
}

CropQuality Soil::calculate_quality(const double random_mult) const {
    if (planted_crop == nullptr) {
        throw InvalidCropError();
    }
    const double total_delay =
            (planted_crop->get_harvest_delay() + planted_crop->get_watering_delay()) * random_mult;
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

void Soil::treat_soil() { is_treated = true; }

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

std::optional<HarvestedCrop> Soil::harvest(const double random_mult) {
    if (planted_crop != nullptr && planted_crop->is_ready_to_harvest()) {
        const CropType crop = planted_crop->get_type();
        const CropQuality quality = calculate_quality(random_mult);
        const int crop_base_gold_price = planted_crop->get_base_gold_price();
        if (planted_crop->should_harvest_and_remove()) {
            planted_crop.reset();
        }
        return HarvestedCrop{crop, quality, crop_base_gold_price};
    }
    return std::nullopt;
}

bool Soil::is_soil_treated() const { return is_treated; }

bool Soil::has_crop() const { return planted_crop != nullptr; }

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

int HarvestedCrop::get_sell_price() const {
    switch (quality) {
        case CropQuality::PERFECT: {
            return crop_base_gold_price * 8;
        }
        case CropQuality::INCREDIBLE: {
            return crop_base_gold_price * 4;
        }
        case CropQuality::EXCELLENT: {
            return crop_base_gold_price * 2;
        }
        case CropQuality::GOOD: {
            return crop_base_gold_price * 1.25;
        }
        case CropQuality::BASE: {
            return crop_base_gold_price;
        }
        default: {
            throw InvalidCropError();
        }
    }
}

std::optional<CropType> Soil::get_crop_type() const {
    if (planted_crop == nullptr) {
        return std::nullopt;
    }
    return planted_crop->get_type();
}
