#include "flame.h"

#include <cmath>

#include "../../server_error.h"

Flame::Flame(const FlameType type, const double x, const double y, const double direction_x,
             const double direction_y, const double speed, const int damage_hp):
        type(type),
        position({x, y}),
        direction_x(0),
        direction_y(0),
        speed(speed),
        damage_hp(damage_hp) {
    const double length = std::hypot(direction_x, direction_y);
    if (length == 0.0) {
        throw InvalidDirectionError();
    }
    if (speed <= 0.0) {
        throw InvalidSpeedError();
    }
    if (damage_hp <= 0) {
        throw InvalidHpError();
    }
    this->direction_x = direction_x / length;
    this->direction_y = direction_y / length;
}

void Flame::add_time(const int time) {
    if (time < 0) {
        throw InvalidTimeError();
    }
    const double seconds = time / 1000.0;
    position.x += direction_x * speed * seconds;
    position.y += direction_y * speed * seconds;
}

WorldPosition Flame::get_position() const { return position; }

int Flame::get_damage() const { return damage_hp; }

FlameType Flame::get_type() const { return type; }
