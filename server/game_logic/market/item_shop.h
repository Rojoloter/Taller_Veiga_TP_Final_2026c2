#ifndef ITEM_SHOP_H
#define ITEM_SHOP_H
#include "shop_catalog.h"
#include "../player.h"


class ItemShop {
    ShopCatalog selling_catalog;
    ShopCatalog buying_catalog;

    int get_buying_price(const Item& item) const;

public:
    explicit ItemShop(const ShopCatalog& selling_catalog, const ShopCatalog& buying_catalog);

    //Devuelve el catalogo de la tienda
    const ShopCatalog& get_catalog() const;

    //Permite a la tienda venderle un item del catalogo de ventas a un jugador
    void sell_to(Player& player, ItemType item, int quantity, int current_day) const;

    //Permite a la tienda comprarle un item del catalogo de compras a un jugador
    void buy_from(Player& player, int slot, int quantity, int current_day) const;
};


#endif
