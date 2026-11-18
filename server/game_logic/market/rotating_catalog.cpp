#include "rotating_catalog.h"

#include "../../server_error.h"

RotatingCatalog::RotatingCatalog(const std::map<ItemType, int>& products) {
    const ShopCatalog validated_catalog = ShopCatalog(products); //Esto para usar los chequeos del constructor
    if (products.size() < PRODUCTS_PER_DAY) {
        throw InvalidItemError();
    }
    for (const auto& product : validated_catalog.get_products()) {
        this->products.push_back(product);
    }
}

ShopCatalog RotatingCatalog::get_catalog_for_day(const int day) const {
    if (day < 1) {
        throw InvalidTimeError();
    }
    const std::size_t start = ((static_cast<std::size_t>(day) - 1) * PRODUCTS_PER_DAY) % products.size();
    std::map<ItemType, int> daily_products;
    for (int i = 0; i < PRODUCTS_PER_DAY; i++) {
        const auto& product = products[(start + i) % products.size()];
        daily_products.emplace(product.first, product.second);
    }
    return ShopCatalog(daily_products);
}