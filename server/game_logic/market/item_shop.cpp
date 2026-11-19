#include "item_shop.h"

#include "../../server_error.h"

ItemShop::ItemShop(const ShopCatalog& selling_catalog, const ShopCatalog& buying_catalog):
selling_catalog(selling_catalog), buying_catalog(buying_catalog) {}

int ItemShop::get_buying_price(const Item &item) const {
    const int price = buying_catalog.get_item_price(item.get_type());
    if (!item.get_quality().has_value()) {
        return price;
    }
    switch (item.get_quality().value()) {
        case CropQuality::PERFECT: {
            return price * 8;
        }
        case CropQuality::INCREDIBLE: {
            return price * 4;
        }
        case CropQuality::EXCELLENT: {
            return price * 2;
        }
        case CropQuality::GOOD: {
            return price * 1.25;
        }
        case CropQuality::BASE: {
            return price;
        }
        default: {
            throw InvalidCropError();
        }
    }
}

const ShopCatalog &ItemShop::get_catalog() const {
    return selling_catalog;
}

void ItemShop::sell_to(Player &player, const ItemType item, const int quantity, const int current_day) const {
    int price = selling_catalog.get_item_price(item);
    if (player.has_market_bonus(current_day)) {
        price /= 2;
    }
    player.buy_item(Item(item), quantity, price);
}

void ItemShop::buy_from(Player &player, const int slot, const int quantity, const int current_day) const {
    const std::optional<ItemStack>& stack = player.get_inventory().get_slot(slot);
    if (!stack.has_value()) {
        throw EmptySlotError();
    }
    int price = get_buying_price(stack->item);
    if (player.has_market_bonus(current_day)) {
        price *= 2;
    }
    player.sell_item(slot, quantity, price);
}
