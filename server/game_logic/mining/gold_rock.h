#ifndef GOLD_ROCK_H
#define GOLD_ROCK_H
#include "mineral_rock.h"

class GoldRock: public MineralRock{
    static constexpr int MINING_TIME_MS = 6000;

public:
    GoldRock();
};


#endif
