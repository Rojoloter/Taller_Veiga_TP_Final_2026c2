#ifndef ORC_H
#define ORC_H
#include "enemy.h"


class Orc: public Enemy {
    static constexpr double SILVER_DROP_PROBABILITY = 0.20;

public:
    using Enemy::Enemy;

    EnemyLoot generate_loot(std::mt19937& generator) const override;
};


#endif
