#include "orc.h"

EnemyLoot Orc::generate_loot(std::mt19937& generator) const {
    EnemyLoot loot = Enemy::generate_loot(generator);
    std::uniform_real_distribution<double> distribution(0, 1);
    const double random_prob = distribution(generator);
    if (random_prob < SILVER_DROP_PROBABILITY) {
        loot.mineral = MineralType::SILVER;
    }
    return loot;
}
