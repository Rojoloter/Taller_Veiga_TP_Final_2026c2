#ifndef ROTATING_CATALOG_H
#define ROTATING_CATALOG_H

#include <utility>
#include <vector>

#include "shop_catalog.h"

class RotatingCatalog {
    static constexpr int PRODUCTS_PER_DAY = 7;

    std::vector<std::pair<ItemType, int>> products;

public:
    explicit RotatingCatalog(const std::map<ItemType, int>& products);

    //Devuelve los siete productos ofrecidos en el día indicado
    ShopCatalog get_catalog_for_day(int day) const;
};

#endif