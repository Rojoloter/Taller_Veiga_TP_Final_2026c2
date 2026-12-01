#include "skeleton.h"

#include "../../server_error.h"

Skeleton::Skeleton(const EnemyStats& stats, const int resurrection_time_needed,
                   const WorldPosition initial_position):
        Enemy(stats, initial_position),
        resurrection_time_needed(resurrection_time_needed),
        current_death_time(0) {
    if (resurrection_time_needed <= 0) {
        throw InvalidTimeError();
    }
}

void Skeleton::add_time(const int time) {
    Enemy::add_time(time);
    if (current_hp == 0) {
        if (current_death_time + time >= resurrection_time_needed) {
            current_death_time = 0;
            current_hp = stats.total_hp;
        } else {
            current_death_time += time;
        }
    }
}
