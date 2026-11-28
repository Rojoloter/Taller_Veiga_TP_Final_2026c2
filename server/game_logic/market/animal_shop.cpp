#include "animal_shop.h"

#include "../../server_error.h"

AnimalShop::AnimalShop(const AnimalPrices cow, const AnimalPrices chicken):
        cow_prices(cow), chicken_prices(chicken) {}

void AnimalShop::sell_cow_to(Player& player, Farm& farm, const bool apply_market_bonus) const {
    int cow_price = cow_prices.buy;
    if (apply_market_bonus) {
        cow_price /= 2;
    }
    if (player.get_gold_coins() < cow_price) {
        throw InsufficientGoldError();
    }
    farm.add_cow();
    player.spend_gold_coins(cow_price);
}

void AnimalShop::sell_chicken_to(Player& player, Farm& farm, const bool apply_market_bonus) const {
    int chicken_price = chicken_prices.buy;
    if (apply_market_bonus) {
        chicken_price /= 2;
    }
    if (player.get_gold_coins() < chicken_price) {
        throw InsufficientGoldError();
    }
    farm.add_chicken();
    player.spend_gold_coins(chicken_price);
}

void AnimalShop::buy_cow_from(Player& player, Farm& farm, const int index,
                              const bool apply_market_bonus) const {
    int cow_price = cow_prices.sell;
    if (apply_market_bonus) {
        cow_price *= 2;
    }
    farm.remove_cow(index);
    player.add_gold_coins(cow_price);
}

void AnimalShop::buy_chicken_from(Player& player, Farm& farm, const int index,
                                  const bool apply_market_bonus) const {
    int chicken_price = chicken_prices.sell;
    if (apply_market_bonus) {
        chicken_price *= 2;
    }
    farm.remove_chicken(index);
    player.add_gold_coins(chicken_price);
}
