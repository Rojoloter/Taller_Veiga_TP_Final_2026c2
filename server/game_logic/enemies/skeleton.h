#ifndef SKELETON_H
#define SKELETON_H
#include "enemy.h"


class Skeleton: public Enemy {
    int resurrection_time_needed;  // En milisegundos
    int current_death_time;

public:
    Skeleton(int damage_hp, int total_hp, int resurrection_time_needed,
             WorldPosition initial_position, double base_speed);

    // Pasa el tiempo para el esqueleto, en caso de que necesite revivir
    void add_time(int time);
};


#endif
