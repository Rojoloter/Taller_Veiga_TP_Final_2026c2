#include "vampire.h"

#include "../../server_error.h"

Vampire::Vampire(const VampireType type, const double base_speed, const int damage_hp,
                 const int total_hp, WorldPosition initial_position):
        Enemy(damage_hp, total_hp, initial_position, base_speed),
        type(type),
        is_frenzy(false),
        time_since_blood(0),
        resurrection_pending(false) {
    if (base_speed <= 0) {
        throw InvalidSpeedError();
    }
    if (type == VampireType::MAN) {
        this->damage_hp *= BASE_MULTIPLIER;
    } else if (type == VampireType::WOMAN) {
        this->base_speed *= BASE_MULTIPLIER;
    } else {
        throw InvalidVampireTypeError();
    }
}

int Vampire::attack() {
    const int base_damage = Enemy::attack();
    if (type == VampireType::MAN && is_frenzy) {
        return base_damage * 2;
    }
    return base_damage;
}

double Vampire::get_speed() const {
    if (type == VampireType::WOMAN && is_frenzy) {
        return base_speed * 2;
    }
    return base_speed;
}

void Vampire::enter_frenzy() { is_frenzy = true; }

void Vampire::notify_blood() {
    if (current_hp <= 0) {
        resurrection_pending = true;
    }
}

void Vampire::add_time(const int time) {
    if (time < 0) {
        throw InvalidTimeError();
    }
    if (resurrection_pending) {
        if (time >= RESURRECTION_TIME_MS - time_since_blood) {
            time_since_blood = 0;
            resurrection_pending = false;
            current_hp = total_hp;
        } else {
            time_since_blood += time;
        }
    }
}
