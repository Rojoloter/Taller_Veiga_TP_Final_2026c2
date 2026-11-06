#ifndef VAMPIRE_H
#define VAMPIRE_H
#include "enemy.h"

enum class VampireType {
    WOMAN,
    MAN
};

class Vampire: public Enemy {
    static constexpr double BASE_MULTIPLIER = 1.5;

    VampireType type;
    double base_speed;
    bool is_frenzy;

public:
    Vampire(VampireType type, double base_speed, int damage_hp, int total_hp);

    //Permite atacar al vampiro. Duplica el ataque para el vampiro hombre si está en frenesí
    int attack() override;

    //Devuelve la velocidad del vampiro, doble si es mujer en frenesí
    double get_speed() const;

    //Pone al vampiro en modo frenesí
    void enter_frenzy();
};


#endif
