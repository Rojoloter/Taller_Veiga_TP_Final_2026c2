#include "spike_trap.h"

#include "../../server_error.h"

SpikeTrap::SpikeTrap(const WorldPosition position, const int inactive_ms, const int active_ms, const int damage_hp):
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
