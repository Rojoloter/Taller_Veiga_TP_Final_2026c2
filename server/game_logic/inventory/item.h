#ifndef ITEM_H
#define ITEM_H
#include <optional>

#include "../../../common/messages/types.h"
#include "../farm/crop_quality.h"

class Item {
    static constexpr int DEFAULT_MAX_STACK = 50;
    static constexpr ItemType UNSTACKABLE_ITEMS[] = {ItemType::BED, ItemType::PICKAXE,
                                                     ItemType::SHOVEL, ItemType::SWORD,
                                                     ItemType::WATERING_CAN};

    // Es la misma lista que la de objetos que no se pueden stackear pero son reglas distintas asi
    // que quedan separadas
    static constexpr ItemType UNGIVEABLE_ITEMS[] = {ItemType::BED, ItemType::PICKAXE,
                                                    ItemType::SHOVEL, ItemType::SWORD,
                                                    ItemType::WATERING_CAN};

    ItemType type;
    std::optional<CropQuality> quality;

public:
    explicit Item(ItemType type, std::optional<CropQuality> quality = std::nullopt);

    // Devuelve el tipo de item
    ItemType get_type() const;

    // Devuelve la calidad del item, en caso de que sea un cultivo. Devuelve nullopt en caso
    // contrario
    std::optional<CropQuality> get_quality() const;

    // Indica si se le puede stackear otro item
    bool can_stack_with(const Item& other) const;

    // Devuelve el limite a stackear. Para algunos items especificos el limite es 1, para el resto
    // es el default
    int get_stack_limit() const;

    // Indica si el item se puede vender
    bool can_be_given() const;
};

#endif
