#ifndef COAL_ROCK_H
#define COAL_ROCK_H

#include "mineral_rock.h"

class CoalRock: public MineralRock {
    static constexpr int MINING_TIME_MS = 500;
    static constexpr int COIN_SELL_PRICE = 10;

public:
    CoalRock();
};

#endif
