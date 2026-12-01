#ifndef LAPIS_ROCK_H
#define LAPIS_ROCK_H
#include "mineral_rock.h"


class LapisRock: public MineralRock {
    static constexpr int MINING_TIME_MS = 1500;
    static constexpr double BREAKING_PROB = 0.15;  // TODO: Sacar esto a la futura mina
    static constexpr int COIN_SELL_PRICE = 40;

public:
    LapisRock();

    // Permite extraer el LapisLazuli de la roca, con un 15% de posibilidades de que se rompa y no
    // extraiga nada
    MiningResult extract(std::mt19937& generator) override;
};


#endif
