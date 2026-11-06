#include "enemy.h"

#include "../../server_error.h"

Enemy::Enemy(const int damage_hp, const int total_hp): damage_hp(damage_hp), total_hp(total_hp), current_hp(total_hp) {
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
