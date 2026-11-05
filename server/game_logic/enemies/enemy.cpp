#include "enemy.h"

#include "../../server_error.h"

Enemy::Enemy(const int total_hp): total_hp(total_hp), current_hp(total_hp) {
    if (total_hp < 0) {
        throw InvalidHpError();
    }
}

void Enemy::receive_damage(const int damage_hp) {
    if (damage_hp < 0) {
        throw InvalidHpError();
    }
    if (current_hp - damage_hp < 0) {
        current_hp = 0;
    } else {
        current_hp -= damage_hp;
    }
}

int Enemy::get_current_hp() const {
    return current_hp;
}