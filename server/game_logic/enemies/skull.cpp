#include "skull.h"

#include "../../server_error.h"

Skull::Skull(const FlameType flame_type, const double flame_speed, const int damage_hp, const int total_hp):
Enemy(damage_hp, total_hp), flame_type(flame_type), flame_speed(flame_speed) {
    if (flame_speed <= 0) {
        throw InvalidSpeedError();
    }
    if (flame_type == FlameType::GREEN) {
        this->flame_speed *= 0.5;
        this->damage_hp *= 2;
    } else if (flame_type != FlameType::BLUE) {
        throw InvalidFlameTypeError();
    }
}

void Skull::receive_damage(int) {
    //No puede recibir daño
}

double Skull::get_flame_speed() const {
    return flame_speed;
}

FlameType Skull::get_flame() const {
    return flame_type;
}
