#ifndef TRAP_H
#define TRAP_H
#include "../world_position.h"


class Trap {
protected:
    WorldPosition position;
    int inactive_ms;
    int active_ms;
    int cycle_time_ms;

    Trap(WorldPosition position, int inactive_ms, int active_ms);
public:

    //Transcurre el tiempo para las trampas
    virtual void add_time(int time);

    //Indica si la trampa se encuentra activa
    bool is_active() const;

    //Devuelve la posicion de la trampa
    WorldPosition get_position() const;

    virtual ~Trap() = default;
};


#endif
