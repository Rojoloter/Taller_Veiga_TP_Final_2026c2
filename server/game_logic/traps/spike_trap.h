#ifndef SPIKE_TRAP_H
#define SPIKE_TRAP_H
#include "trap.h"


class SpikeTrap: public Trap {
    int damage_hp;

public:
    SpikeTrap(WorldPosition position, int inactive_ms, int active_ms, int damage_hp);

    //Devuelve el daño que provoca la trampa si está activa, o 0 si está inactiva
    int get_damage() const;
};


#endif
