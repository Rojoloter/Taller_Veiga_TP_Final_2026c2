#include "skull.h"

#include "../../server_error.h"

Skull::Skull(const FlameType flame_type, const double flame_speed, const int damage_hp,
             const int total_hp, WorldPosition initial_position, const double base_speed):
        Enemy(damage_hp, total_hp, initial_position, base_speed),
        flame_type(flame_type),
        flame_speed(flame_speed) {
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
    // No puede recibir daño
}

double Skull::get_flame_speed() const { return flame_speed; }

FlameType Skull::get_flame() const { return flame_type; }

Flame Skull::shoot(const WorldPosition target) const {
    return Flame(flame_type, position.x, position.y, target.x - position.x, target.y - position.y,
                 flame_speed, damage_hp);
}
