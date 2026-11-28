#include "orc.h"

#include "../../../common/game/mineral_type.h"

Orc::Orc(const EnemyStats& stats, WorldPosition initial_position): Enemy(stats, initial_position) {}

EnemyLoot Orc::generate_loot(std::mt19937& generator) const {
    EnemyLoot loot = Enemy::generate_loot(generator);
    std::uniform_real_distribution<double> distribution(0, 1);
    const double random_prob = distribution(generator);
    if (random_prob < SILVER_DROP_PROBABILITY) {
        loot.mineral = MineralType::SILVER;
    }
    return loot;
}
