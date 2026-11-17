#ifndef ENEMY_H
#define ENEMY_H
#include <optional>
#include <random>

#include "../../../common/mineral_type.h"
#include "../world_position.h"

struct EnemyLoot {
    int gold_coins;
    std::optional<MineralType> mineral;  // El unico que droppea mineral es el orco, para el resto
                                         // de enemigos esto es nullopt
};

class Enemy {
    static constexpr int MIN_GOLD_COINS_DROPPED = 0;
    static constexpr int MAX_GOLD_COINS_DROPPED = 8;

protected:
    int damage_hp;
    int total_hp;
    int current_hp;
    WorldPosition position;
    double base_speed;

public:
    explicit Enemy(int damage_hp, int total_hp, WorldPosition initial_position, double base_speed);

    // Hace que el enemigo ataque, y devuelve la cantidad de daño que produce
    virtual int attack();

    // Le quita vida al enemigo
    virtual void receive_damage(int damage);

    // Devuelve la vida actual del enemigo
    int get_current_hp() const;

    // Genera el loot que droppea el enemigo muerto
    virtual EnemyLoot generate_loot(std::mt19937& generator) const;

    // Devuelve la posicion actual del enemigo
    WorldPosition get_position() const;

    // Devuelve la velocidad del enemigo
    virtual double get_speed() const;

    // Desplaza al enemigo hacia el objetivo. Se mueve una cantidad dependiente del tiempo
    // transcurrido (en ms)
    void move_towards(WorldPosition target, int time);

    virtual ~Enemy() = default;
};


#endif
