#include "trap.h"

#include "../../server_error.h"

Trap::Trap(const WorldPosition position, const int inactive_ms, const int active_ms):
position(position), inactive_ms(inactive_ms), active_ms(active_ms), cycle_time_ms(0) {
    if (inactive_ms <= 0 || active_ms <= 0) {
        throw InvalidTimeError();
    }
}

void Trap::add_time(const int time) {
    if (time < 0) {
        throw InvalidTimeError();
    }
    const int cycle_duration = inactive_ms + active_ms;
    cycle_time_ms = (cycle_time_ms + time) % cycle_duration;
}

bool Trap::is_active() const {
    return cycle_time_ms >= inactive_ms;
}

WorldPosition Trap::get_position() const {
    return position;
}
