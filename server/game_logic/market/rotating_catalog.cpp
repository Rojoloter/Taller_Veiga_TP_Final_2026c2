#include "rotating_catalog.h"

#include <map>

#include "../../server_error.h"

RotatingCatalog::RotatingCatalog(const std::map<ItemType, int>& products,
                                 const int products_per_day):
        products_per_day(products_per_day) {
    const ShopCatalog validated_catalog =
            ShopCatalog(products);  // Esto para usar los chequeos del constructor
    if (products_per_day < 1 || products.size() < static_cast<std::size_t>(products_per_day)) {
        throw InvalidItemError();
    }
    for (const auto& product: validated_catalog.get_products()) {
        this->products.push_back(product);
    }
}

ShopCatalog RotatingCatalog::get_catalog_for_day(const int day) const {
    if (day < 1) {
        throw InvalidTimeError();
    }
    const std::size_t start =
            ((static_cast<std::size_t>(day) - 1) * products_per_day) % products.size();
    std::map<ItemType, int> daily_products;
    for (int i = 0; i < products_per_day; i++) {
        const auto& product = products[(start + i) % products.size()];
        daily_products.emplace(product.first, product.second);
    }
    return ShopCatalog(daily_products);
}
