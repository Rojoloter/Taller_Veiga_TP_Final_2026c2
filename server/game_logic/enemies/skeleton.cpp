#include "skeleton.h"

#include "../../server_error.h"

Skeleton::Skeleton(const int damage_hp, const int total_hp, const int resurrection_time_needed,
                   WorldPosition initial_position, const double base_speed):
        Enemy(damage_hp, total_hp, initial_position, base_speed),
        resurrection_time_needed(resurrection_time_needed),
        current_death_time(0) {
    if (resurrection_time_needed <= 0) {
        throw InvalidTimeError();
    }
}

void Skeleton::add_time(const int time) {
    if (time < 0) {
        throw InvalidTimeError();
    }
    if (current_hp == 0) {
        if (current_death_time + time >= resurrection_time_needed) {
            current_death_time = 0;
            current_hp = total_hp;
        } else {
            current_death_time += time;
        }
    }
}
