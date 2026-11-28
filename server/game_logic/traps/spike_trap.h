#ifndef SPIKE_TRAP_H
#define SPIKE_TRAP_H
#include <set>

#include "../../../common/messages/types.h"

#include "trap.h"

class Player;

class SpikeTrap: public Trap {
    int damage_hp;
    std::set<PlayerId> hit_players;

public:
    SpikeTrap(WorldPosition position, int inactive_ms, int active_ms, int damage_hp);

    // Devuelve el daño que provoca la trampa si está activa, o 0 si está inactiva
    int get_damage() const;

    // Avanza el tiempo y habilita nuevos impactos
    void add_time(int time) override;

    // Daña al jugador si está sobre los pinches activos
    void hit(Player& player);
};


#endif
