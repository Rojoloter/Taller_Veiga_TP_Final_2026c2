#ifndef LAPIS_ROCK_H
#define LAPIS_ROCK_H
#include "mineral_rock.h"
#include <random>


class LapisRock: public MineralRock {
    static constexpr int MINING_TIME_MS = 1500;
    static constexpr double BREAKING_PROB = 0.15; //TODO: Sacar esto a la futura mina
    static constexpr int COIN_SELL_PRICE = 40;

    std::mt19937 generator;
    std::uniform_real_distribution<double> distribution;

public:
    LapisRock();

    //Permite extraer el LapisLazuli de la roca, con un 15% de posibilidades de que se rompa y no extraiga nada
    MiningResult extract() override;
};


#endif
