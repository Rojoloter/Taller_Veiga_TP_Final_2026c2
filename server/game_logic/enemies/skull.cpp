#include "skull.h"

#include "../../server_error.h"

Skull::Skull(const EnemyStats& stats, const FlameType flame_type, const double flame_speed,
    const WorldPosition initial_position):
Enemy(stats, initial_position), flame_type(flame_type), flame_speed(flame_speed) {
    if (flame_speed <= 0) {
        throw InvalidSpeedError();
    }
    if (flame_type == FlameType::GREEN) {
        this->flame_speed *= 0.5;
        this->stats.damage_hp *= 2;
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

std::optional<Flame> Skull::shoot(const WorldPosition target) {
    if (target.x == position.x && target.y == position.y) {
        return std::nullopt;
    }
    if (!try_start_attack(target)) {
        return std::nullopt;
    }
    return Flame (
    flame_type,
    position.x,
    position.y,
    target.x - position.x,
    target.y - position.y,
    flame_speed,
    stats.damage_hp
    );
}

int Skull::attack(WorldPosition) {
    return 0;
}
