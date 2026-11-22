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
    static constexpr double BLOOD_DETECTION_RADIUS = 2.0;

    VampireType type;
    bool is_frenzy;
    int time_since_blood;
    bool resurrection_pending;

public:
    Vampire(const EnemyStats& stats, VampireType type, WorldPosition initial_position);

    //Permite atacar al vampiro. Duplica el ataque para el vampiro hombre si está en frenesí
    int attack(WorldPosition target) override;

    //Devuelve la velocidad del vampiro, doble si es mujer en frenesí
    double get_speed() const override;

    //Pone al vampiro en modo frenesí
    void enter_frenzy();

    //Avisa que hubo sangre cerca de un vampiro muerto para poder revivirlo
    void notify_blood(WorldPosition blood_position);

    //Avanza el tiempo para el vampiro, en caso de que necesite revivir
    void add_time(int time) override;
};


#endif
