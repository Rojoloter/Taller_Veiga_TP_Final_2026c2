#ifndef VAMPIRE_PAIR_H
#define VAMPIRE_PAIR_H
#include "vampire.h"


class VampirePair {
    int pair_id;
    Vampire woman;
    Vampire man;

public:
    VampirePair(int pair_id, const EnemyStats& stats, WorldPosition woman_position,
                WorldPosition man_position);

    // Hace que uno de los vampiros reciba daño
    void receive_damage(VampireType target, int damage);

    // Hace que uno de los vampiros ataque
    int attack(VampireType type, WorldPosition target);

    // Devuelve la vida de uno de los dos vampiros
    int get_current_hp(VampireType type) const;

    // Devuelve la velocidad de uno de los dos vampiros
    double get_speed(VampireType type) const;

    // Le hace saber a uno de los dos vampiros que hay sangre cerca
    void notify_blood(WorldPosition blood_position);

    // Hace pasar el tiempo a ambos vampiros, en caso de que lo necesiten para la resurrección
    void add_time(int time);

    // devuelve el ID del par de vampiros
    int get_id() const;

    // Entrega el loot una sola vez por vampiro, devuelve nullopt si el loot ya se había entregado
    std::optional<EnemyLoot> drop_loot(VampireType type, std::mt19937& generator);

    // Devuelve el vampiro hombre o el vampiro mujer del par
    Vampire& get_vampire(VampireType type);
    const Vampire& get_vampire(VampireType type) const;
};


#endif
