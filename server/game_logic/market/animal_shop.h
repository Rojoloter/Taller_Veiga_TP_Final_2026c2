#ifndef ANIMAL_SHOP_H
#define ANIMAL_SHOP_H

#include "../farm/farm.h"
#include "../player.h"

// Lo que paga el jugador por un animal (compra) y lo que le pagan (venta).
struct AnimalPrices {
    int buy;
    int sell;
};

class AnimalShop {
    AnimalPrices cow_prices;
    AnimalPrices chicken_prices;

public:
    // Por defecto, los precios del enunciado (la venta, igual a la compra).
    explicit AnimalShop(AnimalPrices cow = {Cow::get_sell_price(), Cow::get_sell_price()},
                        AnimalPrices chicken = {Chicken::get_sell_price(),
                                                Chicken::get_sell_price()});

    const AnimalPrices& get_cow_prices() const { return cow_prices; }
    const AnimalPrices& get_chicken_prices() const { return chicken_prices; }

    // Permite venderle vacas a la granja del jugador
    void sell_cow_to(Player& player, Farm& farm, bool apply_market_bonus) const;

    // Permite venderle gallinas a la granja del jugador
    void sell_chicken_to(Player& player, Farm& farm, bool apply_market_bonus) const;

    // Permite comprar una vaca de la granja del jugador
    void buy_cow_from(Player& player, Farm& farm, int index, bool apply_market_bonus) const;

    // Permite comprar una gallina de la granja del jugador
    void buy_chicken_from(Player& player, Farm& farm, int index, bool apply_market_bonus) const;
};

#endif
