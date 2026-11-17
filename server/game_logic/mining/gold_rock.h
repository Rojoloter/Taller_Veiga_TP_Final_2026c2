#ifndef GOLD_ROCK_H
#define GOLD_ROCK_H
#include "mineral_rock.h"

class GoldRock: public MineralRock {
    static constexpr int MINING_TIME_MS = 6000;
    static constexpr int COIN_SELL_PRICE = 80;

public:
    GoldRock();
};


#endif
