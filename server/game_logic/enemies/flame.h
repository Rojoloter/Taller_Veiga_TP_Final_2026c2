#ifndef FLAME_H
#define FLAME_H
#include "../world_position.h"

#include "flame_type.h"


class Flame {
    FlameType type;
    WorldPosition position;
    double direction_x;
    double direction_y;
    double speed;
    int damage_hp;

public:
    Flame(FlameType type, double x, double y, double direction_x, double direction_y, double speed,
          int damage_hp);

    // Avanza el proyectil según el tiempo transcurrido
    void add_time(int time);

    // Devuelve la posicion actual de la llama
    WorldPosition get_position() const;

    // Devuelve el daño de la llama
    int get_damage() const;

    // Devuelve el tipo de llama
    FlameType get_type() const;

    // Deshabilito copia
    Flame(const Flame&) = delete;
    Flame& operator=(const Flame&) = delete;

    // Habilito movimiento
    Flame(Flame&&) noexcept = default;
    Flame& operator=(Flame&&) noexcept = default;
};


#endif
