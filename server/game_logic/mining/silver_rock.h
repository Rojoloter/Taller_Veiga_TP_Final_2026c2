#ifndef SILVER_ROCK_H
#define SILVER_ROCK_H
#include <random>

#include "mineral_rock.h"

class SilverRock: public MineralRock {
    static constexpr int MINING_TIME_MS = 3000;
    static constexpr double ORC_SPAWN_PROB = 0.1;  // TODO: Sacar esto a la futura mina
    static constexpr int COIN_SELL_PRICE = 50;

public:
    SilverRock();

    // Permite extraer la Plata de la roca, con un 10% de posibilidades de que aparezcan orcos
    MiningResult extract(std::mt19937& generator) override;
};


#endif
