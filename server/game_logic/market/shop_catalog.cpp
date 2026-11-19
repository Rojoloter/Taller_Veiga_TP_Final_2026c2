#include "shop_catalog.h"

#include "../../server_error.h"

ShopCatalog::ShopCatalog(const std::map<ItemType, int> &prices) : prices(prices) {
    for (const auto& pair: prices) {
        if (pair.first == ItemType::NONE || pair.second < 0) {
            throw InvalidItemError();
        }
    }
}

int ShopCatalog::get_item_price(const ItemType type) const {
    if (!prices.count(type)) {
        throw ProductNotOfferedError();
    }
    return prices.find(type)->second;
}

const std::map<ItemType, int> &ShopCatalog::get_products() const {
    return prices;
}
