#include "enemy.h"

#include <cmath>

#include "../../server_error.h"

Enemy::Enemy(const EnemyStats& stats, const WorldPosition initial_position):
        attack_cooldown_ms(0),
        loot_dropped(false),
        stats(stats),
        current_hp(stats.total_hp),
        position(initial_position) {
    if (stats.total_hp <= 0 || stats.damage_hp < 0) {
        throw InvalidHpError();
    }
    if (stats.base_speed <= 0.0) {
        throw InvalidSpeedError();
    }
    if (stats.attack_range <= 0.0) {
        throw InvalidAttackRangeError();
    }
    if (stats.attack_interval_ms <= 0) {
        throw InvalidTimeError();
    }
    if (stats.max_gold_dropped < 0) {
        throw InvalidGoldError();
    }
}

bool Enemy::try_start_attack(WorldPosition target) {
    if (current_hp <= 0 || attack_cooldown_ms > 0) {
        return false;
    }
    const double distance = std::hypot(target.x - position.x, target.y - position.y);
    if (distance > stats.attack_range) {
        return false;
    }
    attack_cooldown_ms = stats.attack_interval_ms;
    return true;
}

EnemyLoot Enemy::generate_loot(std::mt19937& generator) const {
    if (current_hp > 0) {
        throw EnemyNotDeadError();
    }
    std::uniform_int_distribution<int> distribution(0, stats.max_gold_dropped);
    return EnemyLoot{distribution(generator), std::nullopt};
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

int Enemy::get_max_hp() const { return stats.total_hp; }

std::optional<EnemyLoot> Enemy::drop_loot(std::mt19937& generator) {
    if (loot_dropped) {
        return std::nullopt;
    }
    const EnemyLoot loot = generate_loot(generator);
    loot_dropped = true;
    return loot;
}

int Enemy::attack(const WorldPosition target) {
    if (!try_start_attack(target)) {
        return 0;
    }
    return stats.damage_hp;
}

WorldPosition Enemy::get_position() const { return position; }

double Enemy::get_speed() const { return stats.base_speed; }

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

void Enemy::add_time(const int time) {
    if (time < 0) {
        throw InvalidTimeError();
    }
    if (time >= attack_cooldown_ms) {
        attack_cooldown_ms = 0;
    } else {
        attack_cooldown_ms -= time;
    }
}

int Enemy::get_id() const { return id; }

void Enemy::set_id(const int new_id) { id = new_id; }

bool Enemy::is_alive() const { return current_hp > 0; }

double Enemy::get_attack_range() const { return stats.attack_range; }

bool Enemy::is_attacking() const { return in_attack_range; }

void Enemy::set_attacking(const bool in_range) { in_attack_range = in_range; }
