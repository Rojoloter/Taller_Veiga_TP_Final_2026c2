#ifndef SKELETON_H
#define SKELETON_H
#include "enemy.h"


class Skeleton: public Enemy {
    int resurrection_time_needed;  // En milisegundos
    int current_death_time;

public:
    Skeleton(const EnemyStats& stats, int resurrection_time_needed, WorldPosition initial_position);

    // Pasa el tiempo para el esqueleto, en caso de que necesite revivir
    void add_time(int time) override;
};


#endif
