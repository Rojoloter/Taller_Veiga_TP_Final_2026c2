#include "decoration.h"

#include "../../server_error.h"

Decoration::Decoration(const ItemType type, const WorldPosition position, const int width,
                       const int height):
        Furniture(position, width, height), type(type) {
    switch (type) {
        case ItemType::CHAIR:
        case ItemType::TABLE:
        case ItemType::LAMP:
        case ItemType::RUG:
        case ItemType::PLANT:
        case ItemType::BOOKCASE:
        case ItemType::PAINTING:
            break;
        default:
            throw InvalidItemError();
    }
}

ItemType Decoration::get_type() const { return type; }
