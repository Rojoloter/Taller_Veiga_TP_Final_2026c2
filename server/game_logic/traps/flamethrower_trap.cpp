#include "flamethrower_trap.h"

#include <cmath>

#include "../../server_error.h"

FlamethrowerTrap::FlamethrowerTrap(const WorldPosition position, const int inactive_ms,
                                   const int active_ms, const FlamethrowerStats& stats):
        Trap(position, inactive_ms, active_ms), stats(stats), shoot_cooldown_ms(0) {

    if (stats.shot_interval_ms <= 0) {
        throw InvalidTimeError();
    }
    const double length = std::hypot(stats.direction_x, stats.direction_y);
    if (length == 0.0) {
        throw InvalidDirectionError();
    }
    if (stats.flame_speed <= 0.0) {
        throw InvalidSpeedError();
    }
    if (stats.damage_hp <= 0) {
        throw InvalidHpError();
    }
}

void FlamethrowerTrap::add_time(const int time) {
    Trap::add_time(time);
    if (time >= shoot_cooldown_ms) {
        shoot_cooldown_ms = 0;
    } else {
        shoot_cooldown_ms -= time;
    }
}

std::optional<Flame> FlamethrowerTrap::shoot() {
    if (shoot_cooldown_ms > 0 || !is_active()) {
        return std::nullopt;
    }
    Flame flame{FlameType::BLUE,
                position.x + stats.direction_x,
                position.y + stats.direction_y,
                stats.direction_x,
                stats.direction_y,
                stats.flame_speed,
                stats.damage_hp};
    shoot_cooldown_ms = stats.shot_interval_ms;
    return flame;
}
