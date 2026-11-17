#include "enemy.h"

#include <cmath>

#include "../../server_error.h"

Enemy::Enemy(const int damage_hp, const int total_hp, const WorldPosition initial_position,
             const double base_speed):
        damage_hp(damage_hp),
        total_hp(total_hp),
        current_hp(total_hp),
        position(initial_position),
        base_speed(base_speed) {
    if (total_hp <= 0 || damage_hp < 0) {
        throw InvalidHpError();
    }
    if (base_speed <= 0.0) {
        throw InvalidSpeedError();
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

int Enemy::get_current_hp() const { return current_hp; }

int Enemy::attack() {
    if (current_hp == 0) {
        return 0;
    }
    return damage_hp;
}

EnemyLoot Enemy::generate_loot(std::mt19937& generator) const {
    if (current_hp > 0) {
        throw EnemyNotDeadError();
    }
    std::uniform_int_distribution<int> distribution(MIN_GOLD_COINS_DROPPED, MAX_GOLD_COINS_DROPPED);
    return EnemyLoot{distribution(generator), std::nullopt};
}

WorldPosition Enemy::get_position() const { return position; }

double Enemy::get_speed() const { return base_speed; }

void Enemy::move_towards(const WorldPosition target, const int time) {
    if (time < 0) {
        throw InvalidTimeError();
    }
    if (get_current_hp() <= 0)
        return;
    const double dx = target.x - position.x;
    const double dy = target.y - position.y;
    const double distance = std::hypot(dx, dy);
    if (distance == 0.0) {
        return;
    }
    const double seconds = time / 1000.0;
    if (get_speed() * seconds >= distance) {
        position = target;
        return;
    }
    position.x += (dx / distance) * get_speed() * seconds;
    position.y += (dy / distance) * get_speed() * seconds;
}
