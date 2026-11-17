#ifndef SKULL_H
#define SKULL_H
#include "../world_position.h"

#include "enemy.h"
#include "flame.h"
#include "flame_type.h"

class Skull: public Enemy {
    FlameType flame_type;
    double flame_speed;

public:
    Skull(FlameType flame_type, double flame_speed, int damage_hp, int total_hp,
          WorldPosition initial_position, double base_speed);

    // Sobreescribe el metodo de recibir daño de la clase Enemy para que no haga nada
    void receive_damage(int) override;

    // Devuelve la velocidad de la flama
    double get_flame_speed() const;

    // Devuelve el tipo de flama
    FlameType get_flame() const;

    // Dispara una llama al objetivo
    Flame shoot(WorldPosition target) const;
};


#endif
