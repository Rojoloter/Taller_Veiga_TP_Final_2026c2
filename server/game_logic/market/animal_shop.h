#ifndef ANIMAL_SHOP_H
#define ANIMAL_SHOP_H

#include "../player.h"
#include "../farm/farm.h"

class AnimalShop {
public:

    //Permite venderle vacas a la granja del jugador
    void sell_cow_to(Player& player, Farm& farm, int current_day) const;

    //Permite venderle gallinas a la granja del jugador
    void sell_chicken_to(Player& player, Farm& farm, int current_day) const;

    //Permite comprar una vaca de la granja del jugador
    void buy_cow_from(Player& player, Farm& farm, int index, int current_day) const;

    //Permite comprar una gallina de la granja del jugador
    void buy_chicken_from(Player& player, Farm& farm, int index, int current_day) const;
};

#endif