#ifndef SKULL_H
#define SKULL_H
#include "enemy.h"

enum class FlameType {
    BLUE,
    GREEN
};

class Skull : public Enemy{
    FlameType flame_type;
    double flame_speed;

public:
    Skull(FlameType flame_type, double flame_speed, int damage_hp, int total_hp);

    //Sobreescribe el metodo de recibir daño de la clase Enemy para que no haga nada
    void receive_damage(int) override;

    //Devuelve la velocidad de la flama
    double get_flame_speed() const;

    //Devuelve el tipo de flama
    FlameType get_flame() const;
};


#endif
