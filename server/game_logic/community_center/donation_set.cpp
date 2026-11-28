#include "donation_set.h"

#include <algorithm>

#include "../../server_error.h"

DonationSet::DonationSet(const std::map<ItemType, int>& required_items,
                         const std::optional<CropQuality> minimum_quality):
        required_items(required_items), minimum_quality(minimum_quality) {

    if (required_items.empty()) {
        throw InvalidItemError();
    }
    if (minimum_quality.has_value()) {
        switch (minimum_quality.value()) {
            case CropQuality::BASE:
            case CropQuality::GOOD:
            case CropQuality::EXCELLENT:
            case CropQuality::INCREDIBLE:
            case CropQuality::PERFECT:
                break;
            default:
                throw InvalidCropError();
        }
    }
    for (const auto& requirement: required_items) {
        if (requirement.first <= ItemType::NONE || requirement.first > ItemType::PAINTING) {
            throw InvalidItemError();
        }
        if (requirement.second <= 0) {
            throw InvalidQuantityError();
        }
        donated_items.emplace(requirement.first, 0);
    }
}

DonationSet::DonationSet(const DonationSetSaveData& data):
        DonationSet(data.required_items, data.minimum_quality) {
    if (data.donated_items.size() != required_items.size()) {
        throw InvalidItemError();
    }
    for (const auto& donation: data.donated_items) {
        const auto requirement = required_items.find(donation.first);
        if (requirement == required_items.end()) {
            throw InvalidItemError();
        }
        if (donation.second < 0 || donation.second > requirement->second) {
            throw InvalidQuantityError();
        }
    }
    donated_items = data.donated_items;
}

void DonationSet::donate(const Item& item, const int quantity) {
    if (quantity <= 0) {
        throw InvalidQuantityError();
    }
    const int remaining = get_remaining_quantity(item.get_type());
    if (quantity > remaining) {
        throw InvalidQuantityError();
    }
    if (minimum_quality.has_value()) {
        const std::optional<CropQuality> quality = item.get_quality();
        if (!quality.has_value() || quality.value() < minimum_quality.value()) {
            throw InvalidCropError();
        }
    }
    donated_items.find(item.get_type())->second += quantity;
}

int DonationSet::get_remaining_quantity(const ItemType type) const {
    if (!required_items.count(type)) {
        throw InvalidItemError();
    }
    return required_items.find(type)->second - donated_items.find(type)->second;
}

bool DonationSet::is_complete() const {
    return std::none_of(required_items.begin(), required_items.end(),
                        [this](const auto& requirement) {
                            return get_remaining_quantity(requirement.first) > 0;
                        });
}

void DonationSet::complete() { donated_items = required_items; }

DonationSetSaveData DonationSet::get_save_data() const {
    return DonationSetSaveData{required_items, donated_items, minimum_quality};
}
