#ifndef VAMPIRE_H
#define VAMPIRE_H
#include "enemy.h"

enum class VampireType {
    WOMAN,
    MAN
};

class Vampire: public Enemy {
    static constexpr double BASE_MULTIPLIER = 1.5;
    static constexpr int RESURRECTION_TIME_MS = 3000;

    VampireType type;
    double base_speed;
    bool is_frenzy;
    int time_since_blood;
    bool resurrection_pending;

public:
    Vampire(VampireType type, double base_speed, int damage_hp, int total_hp, WorldPosition initial_position);

    //Permite atacar al vampiro. Duplica el ataque para el vampiro hombre si está en frenesí
    int attack() override;

    //Devuelve la velocidad del vampiro, doble si es mujer en frenesí
    double get_speed() const;

    //Pone al vampiro en modo frenesí
    void enter_frenzy();

    //Avisa que hubo sangre cerca de un vampiro muerto para poder revivirlo
    void notify_blood();

    //Avanza el tiempo para el vampiro, en caso de que necesite revivir
    void add_time(int time);
};


#endif
