#ifndef ROTATING_CATALOG_H
#define ROTATING_CATALOG_H

#include <map>
#include <utility>
#include <vector>

#include "../../../common/messages/types.h"

#include "shop_catalog.h"

class RotatingCatalog {
    static constexpr int DEFAULT_PRODUCTS_PER_DAY = 7;

    std::vector<std::pair<ItemType, int>> products;
    int products_per_day;

public:
    explicit RotatingCatalog(const std::map<ItemType, int>& products,
                             int products_per_day = DEFAULT_PRODUCTS_PER_DAY);

    // Devuelve los productos ofrecidos en el día indicado
    ShopCatalog get_catalog_for_day(int day) const;
};

#endif
