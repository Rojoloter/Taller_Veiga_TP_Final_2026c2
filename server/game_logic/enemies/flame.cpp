#include "flame.h"

#include <cmath>

#include "../../server_error.h"
#include "../player.h"

Flame::Flame(const FlameType type, const double x, const double y, const double direction_x,
             const double direction_y, const double speed, const int damage_hp):
        type(type),
        position({x, y}),
        direction_x(0),
        direction_y(0),
        speed(speed),
        damage_hp(damage_hp),
        active(true) {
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
    if (!active) {
        return;
    }
    const double seconds = time / 1000.0;
    position.x += direction_x * speed * seconds;
    position.y += direction_y * speed * seconds;
}

WorldPosition Flame::get_position() const { return position; }

int Flame::get_damage() const { return damage_hp; }

FlameType Flame::get_type() const { return type; }

void Flame::hit(Player& player) {
    if (!can_hit(player.get_position())) {
        return;
    }
    player.receive_damage(damage_hp);
    active = false;
}

bool Flame::is_active() const { return active; }

bool Flame::can_hit(const WorldPosition target) const {
    if (!active) {
        return false;
    }
    const double distance = std::hypot(target.x - position.x, target.y - position.y);
    return distance <= HIT_RADIUS;
}

void Flame::stop_if_blocked(const Zone& zone) {
    if (!active) {
        return;
    }
    if (position.x < 0.0 || position.x >= zone.get_width() || position.y < 0.0 ||
        position.y >= zone.get_height()) {
        active = false;
        return;
    }
    const int16_t x = static_cast<int16_t>(std::floor(position.x));
    const int16_t y = static_cast<int16_t>(std::floor(position.y));
    if (!zone.can_walk(x, y)) {
        active = false;
    }
}
