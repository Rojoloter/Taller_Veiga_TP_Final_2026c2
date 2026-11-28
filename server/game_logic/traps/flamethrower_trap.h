#ifndef FLAMETHROWER_TRAP_H
#define FLAMETHROWER_TRAP_H
#include <optional>

#include "../enemies/flame.h"

#include "trap.h"

struct FlamethrowerStats {
    double direction_x;
    double direction_y;
    double flame_speed;
    int damage_hp;
    int shot_interval_ms;
};

class FlamethrowerTrap: public Trap {
    FlamethrowerStats stats;
    int shoot_cooldown_ms;

public:
    FlamethrowerTrap(WorldPosition position, int inactive_ms, int active_ms,
                     const FlamethrowerStats& stats);

    // Pasa el tiempo de la trampa para, además de transcurrir el ciclo de activo/inactivo,
    // transcurrir el cooldown entre disparos
    void add_time(int time) override;

    // Si puede disparar, crea una llama azul, reinicia el cooldown y devuelve una llama azul. Si
    // no, devuelve nullopt
    std::optional<Flame> shoot();
};


#endif
