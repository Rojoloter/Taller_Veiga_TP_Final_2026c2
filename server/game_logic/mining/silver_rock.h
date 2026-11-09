#ifndef SILVER_ROCK_H
#define SILVER_ROCK_H
#include "mineral_rock.h"
#include <random>

class SilverRock: public MineralRock {
    static constexpr int MINING_TIME_MS = 3000;
    static constexpr double ORC_SPAWN_PROB = 0.1; //TODO: Sacar esto a la futura mina

    std::mt19937 generator;
    std::uniform_real_distribution<double> distribution;

public:
    SilverRock();

    //Permite extraer la Plata de la roca, con un 10% de posibilidades de que aparezcan orcos
    MiningResult extract() override;
};


#endif
