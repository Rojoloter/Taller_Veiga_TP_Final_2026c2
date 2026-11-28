#ifndef FLAME_H
#define FLAME_H
#include "../../../common/map/map.h"
#include "../world_position.h"

#include "flame_type.h"

class Player;

class Flame {
    static constexpr double HIT_RADIUS = 0.4;

    FlameType type;
    WorldPosition position;
    double direction_x;
    double direction_y;
    double speed;
    int damage_hp;
    bool active;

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

    // Aplica el daño de un impacto y consume la llama
    void hit(Player& player);

    // Indica si la llama sigue activa
    bool is_active() const;

    // Indica si el último recorrido de la llama alcanza al objetivo
    bool can_hit(WorldPosition target) const;

    // Apaga la llama si salió del mapa o está sobre una baldosa bloqueada
    void stop_if_blocked(const Zone& zone);

    // Deshabilito copia
    Flame(const Flame&) = delete;
    Flame& operator=(const Flame&) = delete;

    // Habilito movimiento
    Flame(Flame&&) noexcept = default;
    Flame& operator=(Flame&&) noexcept = default;
};


#endif
