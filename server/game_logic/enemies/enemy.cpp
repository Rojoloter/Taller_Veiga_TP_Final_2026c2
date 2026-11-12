#include "enemy.h"

#include "../../server_error.h"

Enemy::Enemy(const int damage_hp, const int total_hp, const WorldPosition initial_position):
damage_hp(damage_hp), total_hp(total_hp), current_hp(total_hp), position(initial_position) {
    if (total_hp <= 0 || damage_hp < 0) {
        throw InvalidHpError();
    }
}

void Enemy::receive_damage(const int damage) {
    if (damage < 0) {
        throw InvalidHpError();
    }
    if (current_hp - damage < 0) {
        current_hp = 0;
    } else {
        current_hp -= damage;
    }
}

int Enemy::get_current_hp() const {
    return current_hp;
}

int Enemy::attack() {
    if (current_hp == 0) {
        return 0;
    }
    return damage_hp;
}

EnemyLoot Enemy::generate_loot(std::mt19937 &generator) const {
    if (current_hp > 0) {
        throw EnemyNotDeadError();
    }
    std::uniform_int_distribution<int> distribution(MIN_GOLD_COINS_DROPPED,MAX_GOLD_COINS_DROPPED);
    return EnemyLoot{distribution(generator), std::nullopt};
}

WorldPosition Enemy::get_position() const {
    return position;
}
