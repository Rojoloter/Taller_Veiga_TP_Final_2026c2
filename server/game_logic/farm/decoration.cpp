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

Decoration::Decoration(const DecorationSaveData& data):
        Decoration(data.type, data.position, data.width, data.height) {}

DecorationSaveData Decoration::get_save_data() const {
    return DecorationSaveData{
        .type = type,
        .position = get_position(),
        .width = get_width(),
        .height = get_height()
    };
}
