#ifndef PLAYER_STATS_H
#define PLAYER_STATS_H

struct PlayerStats {
    int max_health;
    int max_energy;
    double base_speed;
    int attack_damage;
    double attack_range;
    int attack_interval_ms;
};

#endif