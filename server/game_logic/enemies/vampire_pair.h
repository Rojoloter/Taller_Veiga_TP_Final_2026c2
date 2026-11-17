#ifndef VAMPIRE_PAIR_H
#define VAMPIRE_PAIR_H
#include "vampire.h"


class VampirePair {
    Vampire woman;
    Vampire man;

public:
    VampirePair(double base_speed, int damage_hp, int total_hp, WorldPosition woman_position,
                WorldPosition man_position);

    // Hace que uno de los vampiros reciba daño
    void receive_damage(VampireType target, int damage);

    // Hace que uno de los vampiros ataque
    int attack(VampireType type);

    // Devuelve la vida de uno de los dos vampiros
    int get_current_hp(VampireType type) const;

    // Devuelve la velocidad de uno de los dos vampiros
    double get_speed(VampireType type) const;

    // Le hace saber a uno de los dos vampiros que hay sangre cerca
    void notify_blood(VampireType type);

    // Hace pasar el tiempo a ambos vampiros, en caso de que lo necesiten para la resurrección
    void add_time(int time);

    //
    EnemyLoot generate_loot(VampireType type, std::mt19937& generator) const;
};


#endif
