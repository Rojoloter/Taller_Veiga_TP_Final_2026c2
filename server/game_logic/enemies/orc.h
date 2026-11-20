#ifndef ORC_H
#define ORC_H
#include "enemy.h"


class Orc: public Enemy {
    static constexpr double SILVER_DROP_PROBABILITY = 0.20;

protected:
    EnemyLoot generate_loot(std::mt19937& generator) const override;
    
public:
    Orc(const EnemyStats& stats, WorldPosition initial_position);
};


#endif
