#include "vampire.h"

#include <cmath>

#include "../../server_error.h"

Vampire::Vampire(const EnemyStats& stats, const VampireType type,
                 const WorldPosition initial_position):
        Enemy(stats, initial_position),
        type(type),
        is_frenzy(false),
        time_since_blood(0),
        resurrection_pending(false) {
    if (stats.base_speed <= 0) {
        throw InvalidSpeedError();
    }
    if (type == VampireType::MAN) {
        this->stats.damage_hp *= BASE_MULTIPLIER;
    } else if (type == VampireType::WOMAN) {
        this->stats.base_speed *= BASE_MULTIPLIER;
    } else {
        throw InvalidVampireTypeError();
    }
}

int Vampire::attack(const WorldPosition target) {
    const int base_damage = Enemy::attack(target);
    if (type == VampireType::MAN && is_frenzy) {
        return base_damage * 2;
    }
    return base_damage;
}

double Vampire::get_speed() const {
    if (type == VampireType::WOMAN && is_frenzy) {
        return stats.base_speed * 2;
    }
    return stats.base_speed;
}

void Vampire::enter_frenzy() { is_frenzy = true; }

void Vampire::notify_blood(WorldPosition blood_position) {
    if (current_hp > 0 || resurrection_pending) {
        return;
    }
    const double distance =
            std::hypot(blood_position.x - position.x, blood_position.y - position.y);
    if (distance <= BLOOD_DETECTION_RADIUS) {
        time_since_blood = 0;
        resurrection_pending = true;
    }
}

void Vampire::add_time(const int time) {
    Enemy::add_time(time);
    if (resurrection_pending) {
        if (time >= RESURRECTION_TIME_MS - time_since_blood) {
            time_since_blood = 0;
            resurrection_pending = false;
            current_hp = stats.total_hp;
        } else {
            time_since_blood += time;
        }
    }
}
