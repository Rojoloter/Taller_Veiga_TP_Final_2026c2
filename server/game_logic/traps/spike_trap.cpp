#include "spike_trap.h"

#include <cmath>

#include "../../server_error.h"
#include "../player.h"

SpikeTrap::SpikeTrap(const WorldPosition position, const int inactive_ms, const int active_ms,
                     const int damage_hp):
        Trap(position, inactive_ms, active_ms), damage_hp(damage_hp) {
    if (damage_hp <= 0) {
        throw InvalidHpError();
    }
}

int SpikeTrap::get_damage() const {
    if (is_active()) {
        return damage_hp;
    }
    return 0;
}

void SpikeTrap::add_time(const int time) {
    const int remaining = inactive_ms + active_ms - cycle_time_ms;
    const bool new_cycle = time >= remaining;
    Trap::add_time(time);
    if (new_cycle) {
        hit_players.clear();
    }
}

void SpikeTrap::hit(Player& player) {
    if (!is_active() || player.is_unconscious()) {
        return;
    }
    if (hit_players.count(player.get_id()) > 0) {
        return;
    }
    const WorldPosition target = player.get_position();
    if (std::floor(target.x) != std::floor(position.x) ||
        std::floor(target.y) != std::floor(position.y)) {
        return;
    }
    player.receive_damage(damage_hp);
    hit_players.insert(player.get_id());
}
