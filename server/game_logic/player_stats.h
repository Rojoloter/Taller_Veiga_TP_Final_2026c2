#ifndef PLAYER_STATS_H
#define PLAYER_STATS_H

struct PlayerStats {
    int max_health;
    int max_energy;
    double base_speed;
    int attack_damage;
    double attack_range;
    int attack_interval_ms;
    // Energía que gasta cada acción que hace el propio jugador.
    int attack_energy_cost = 1;
    int mining_energy_cost = 1;
    int furniture_energy_cost = 1;
    int animal_collection_energy_cost = 1;
};

#endif
