#ifndef SHOP_CATALOG_H
#define SHOP_CATALOG_H
#include <map>

#include "../../../common/messages/types.h"


class ShopCatalog {
    std::map<ItemType, int> prices;

public:
    explicit ShopCatalog(const std::map<ItemType, int>& prices);

    // Devuelve el precio de un item especifico del catalogo. Lanza error si el item no está en el
    // catalogo
    int get_item_price(ItemType type) const;

    // Devuelve el catalogo de productos y precios
    const std::map<ItemType, int>& get_products() const;
};


#endif
