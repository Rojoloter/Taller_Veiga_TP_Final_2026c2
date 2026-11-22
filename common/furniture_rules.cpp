#include "furniture_rules.h"

bool is_furniture(ItemType type) {
    switch (type) {
        case ItemType::BED:
        case ItemType::CHEST:
        case ItemType::CHAIR:
        case ItemType::TABLE:
        case ItemType::LAMP:
        case ItemType::RUG:
        case ItemType::PLANT:
        case ItemType::BOOKCASE:
        case ItemType::PAINTING:
            return true;
        default:
            return false;
    }
}

FurnitureSize furniture_size(ItemType type) {
    switch (type) {
        case ItemType::TABLE:
        case ItemType::BOOKCASE:
            return {2, 1};
        case ItemType::BED:
            return {1, 2};  // vertical: almohada arriba
        case ItemType::RUG:
            return {2, 2};
        default:
            return {1, 1};
    }
}

bool allowed_outside(ItemType type) { return type != ItemType::BED; }

bool is_walkable_furniture(ItemType type) { return type == ItemType::RUG; }
