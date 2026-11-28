#ifndef SKULL_H
#define SKULL_H
#include <optional>

#include "../world_position.h"

#include "enemy.h"
#include "flame.h"
#include "flame_type.h"

class Skull: public Enemy {
    FlameType flame_type;
    double flame_speed;

public:
    Skull(const EnemyStats& stats, FlameType flame_type, double flame_speed,
          WorldPosition initial_position);

    // Sobreescribe el metodo de recibir daño de la clase Enemy para que no haga nada
    void receive_damage(int) override;

    // Devuelve la velocidad de la flama
    double get_flame_speed() const;

    // Devuelve el tipo de flama
    FlameType get_flame() const;

    // Dispara una llama al objetivo, siempre y cuando el objetivo sea alcanzable y la calavera
    // pueda atacar
    std::optional<Flame> shoot(WorldPosition target);

    // Las calaveras atacan mediante proyectiles con el metodo shoot, por lo que esto devuelve
    // siempre 0
    int attack(WorldPosition target) override;
};


#endif
