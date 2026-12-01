#ifndef MINE_CHEST_H
#define MINE_CHEST_H

#include "../inventory/chest.h"

class MineChest: public Chest {
    int gold_coins;
    bool gold_collected;

public:
    MineChest(WorldPosition position, int gold_coins);

    // Entrega las monedas por encontrar el cofre una sola vez. Después devuelve 0
    int collect_gold_coins();

    // Indica si ya se looteó
    bool was_opened() const;
};

#endif
