#include "item_shop.h"

#include <utility>

#include "../../server_error.h"

std::map<CropQuality, double> default_quality_multipliers() {
    return {{CropQuality::BASE, 1.0},
            {CropQuality::GOOD, 1.25},
            {CropQuality::EXCELLENT, 2.0},
            {CropQuality::INCREDIBLE, 4.0},
            {CropQuality::PERFECT, 8.0}};
}

ItemShop::ItemShop(const ShopCatalog& selling_catalog, const ShopCatalog& buying_catalog,
                   std::map<CropQuality, double> quality_multipliers):
        selling_catalog(selling_catalog),
        buying_catalog(buying_catalog),
        quality_multipliers(std::move(quality_multipliers)) {}

int ItemShop::get_buying_price(const Item& item) const {
    const int price = buying_catalog.get_item_price(item.get_type());
    if (!item.get_quality().has_value()) {
        return price;
    }
    const auto multiplicador = quality_multipliers.find(item.get_quality().value());
    if (multiplicador == quality_multipliers.end()) {
        throw InvalidCropError();
    }
    return static_cast<int>(price * multiplicador->second);
}

const ShopCatalog& ItemShop::get_catalog() const { return selling_catalog; }

void ItemShop::sell_to(Player& player, const ItemType item, const int quantity,
                       const int current_day) const {
    int price = selling_catalog.get_item_price(item);
    if (player.has_market_bonus(current_day)) {
        price /= 2;
    }
    player.buy_item(Item(item), quantity, price);
}

void ItemShop::buy_from(Player& player, const int slot, const int quantity,
                        const int current_day) const {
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
