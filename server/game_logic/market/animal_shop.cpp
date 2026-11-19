#include "animal_shop.h"

#include "../../server_error.h"

void AnimalShop::sell_cow_to(Player &player, Farm &farm, const int current_day) const {
    int cow_price = Cow::get_sell_price();
    if (player.has_market_bonus(current_day)) {
        cow_price /= 2;
    }
    if (player.get_gold_coins() < cow_price) {
        throw InsufficientGoldError();
    }
    farm.add_cow();
    player.spend_gold_coins(cow_price);
}

void AnimalShop::sell_chicken_to(Player &player, Farm &farm, const int current_day) const {
    int chicken_price = Chicken::get_sell_price();
    if (player.has_market_bonus(current_day)) {
        chicken_price /= 2;
    }
    if (player.get_gold_coins() < chicken_price) {
        throw InsufficientGoldError();
    }
    farm.add_chicken();
    player.spend_gold_coins(chicken_price);
}

void AnimalShop::buy_cow_from(Player& player, Farm& farm, const int index, const int current_day) const {
    int cow_price = Cow::get_sell_price();
    if (player.has_market_bonus(current_day)) {
        cow_price *= 2;
    }
    farm.remove_cow(index);
    player.add_gold_coins(cow_price);
}

void AnimalShop::buy_chicken_from(Player& player, Farm& farm, const int index, const int current_day) const {
    int chicken_price = Chicken::get_sell_price();
    if (player.has_market_bonus(current_day)) {
        chicken_price *= 2;
    }
    farm.remove_chicken(index);
    player.add_gold_coins(chicken_price);
}
