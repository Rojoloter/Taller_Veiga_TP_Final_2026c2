#ifndef ITEM_SHOP_H
#define ITEM_SHOP_H
#include <map>

#include "../../../common/messages/types.h"
#include "../farm/crop_quality.h"
#include "../player.h"

#include "shop_catalog.h"

// Cuánto se multiplica el precio de un cultivo según su calidad (enunciado).
std::map<CropQuality, double> default_quality_multipliers();


class ItemShop {
    ShopCatalog selling_catalog;
    ShopCatalog buying_catalog;
    std::map<CropQuality, double> quality_multipliers;

    int get_buying_price(const Item& item) const;

public:
    ItemShop(const ShopCatalog& selling_catalog, const ShopCatalog& buying_catalog,
             std::map<CropQuality, double> quality_multipliers = default_quality_multipliers());

    // Devuelve el catalogo de la tienda
    const ShopCatalog& get_catalog() const;

    // Permite a la tienda venderle un item del catalogo de ventas a un jugador
    void sell_to(Player& player, ItemType item, int quantity, bool apply_market_bonus) const;

    // Permite a la tienda comprarle un item del catalogo de compras a un jugador
    void buy_from(Player& player, int slot, int quantity, bool apply_market_bonus) const;
};


#endif
