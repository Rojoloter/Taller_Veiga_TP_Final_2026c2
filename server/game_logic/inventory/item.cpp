#include "item.h"

#include <algorithm>
#include <iterator>

#include "../../server_error.h"

Item::Item(const ItemType type, const std::optional<CropQuality> quality):
        type(type), quality(quality) {
    if (type <= ItemType::NONE || type > ItemType::PAINTING) {
        throw InvalidItemError();
    }
    const bool is_crop = type == ItemType::STRAWBERRY || type == ItemType::GREEN_ONION ||
                         type == ItemType::POTATO || type == ItemType::PUMPKIN;
    if ((is_crop && !quality.has_value()) || (!is_crop && quality.has_value())) {
        throw InvalidItemError();
    }
    if (quality.has_value()) {
        switch (*quality) {
            case CropQuality::BASE:
            case CropQuality::GOOD:
            case CropQuality::EXCELLENT:
            case CropQuality::INCREDIBLE:
            case CropQuality::PERFECT:
                break;
            default:
                throw InvalidItemError();
        }
    }
}

ItemType Item::get_type() const { return type; }

std::optional<CropQuality> Item::get_quality() const { return quality; }

bool Item::can_stack_with(const Item& other) const {
    return type == other.type && quality == other.quality;
}

int Item::get_stack_limit() const {
    const ItemType* item =
            std::find(std::begin(UNSTACKABLE_ITEMS), std::end(UNSTACKABLE_ITEMS), type);
    if (item != std::end(UNSTACKABLE_ITEMS)) {
        return 1;
    }
    return DEFAULT_MAX_STACK;
}

bool Item::can_be_given() const {
    const ItemType* item =
            std::find(std::begin(UNGIVEABLE_ITEMS), std::end(UNGIVEABLE_ITEMS), type);
    if (item != std::end(UNGIVEABLE_ITEMS)) {
        return false;
    }
    return true;
}
