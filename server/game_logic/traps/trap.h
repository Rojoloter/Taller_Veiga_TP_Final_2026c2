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

    // Habilito movimiento desde las clases hijas
    Trap(Trap&&) noexcept = default;
    Trap& operator=(Trap&&) noexcept = default;

public:
    // Transcurre el tiempo para las trampas
    virtual void add_time(int time);

    // Indica si la trampa se encuentra activa
    bool is_active() const;

    // Devuelve la posicion de la trampa
    WorldPosition get_position() const;

    // Deshabilito copia
    Trap(const Trap&) = delete;
    Trap& operator=(const Trap&) = delete;

    virtual ~Trap() = default;
};


#endif
