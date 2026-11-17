#ifndef ENEMY_H
#define ENEMY_H
#include <optional>
#include "../../../common/mineral_type.h"
#include <random>

#include "../world_position.h"

struct EnemyLoot {
    int gold_coins;
    std::optional<MineralType> mineral; //El unico que droppea mineral es el orco, para el resto de enemigos esto es nullopt
};

struct EnemyStats {
    int damage_hp;
    int total_hp;
    double base_speed;
    double attack_range;
    int attack_interval_ms;
};

class Enemy {
    static constexpr int MIN_GOLD_COINS_DROPPED = 0;
    static constexpr int MAX_GOLD_COINS_DROPPED = 8;
    int attack_cooldown_ms;

protected:
    EnemyStats stats;
    int current_hp;
    WorldPosition position;

    //Intenta iniciar un ataque al objetivo. Devuelve true si lo logró, false en caso contrario
    bool try_start_attack(WorldPosition target);

    explicit Enemy(const EnemyStats& stats, WorldPosition initial_position);
public:

    //Hace que el enemigo ataque a un objetivo, y devuelve la cantidad de daño que produce a dicho objetivo
    virtual int attack(WorldPosition target);

    //Le quita vida al enemigo
    virtual void receive_damage(int damage);

    //Devuelve la vida actual del enemigo
    int get_current_hp() const;

    //Genera el loot que droppea el enemigo muerto
    virtual EnemyLoot generate_loot(std::mt19937& generator) const;

    //Devuelve la posicion actual del enemigo
    WorldPosition get_position() const;

    //Devuelve la velocidad del enemigo
    virtual double get_speed() const;

    //Desplaza al enemigo hacia el objetivo. Se mueve una cantidad dependiente del tiempo transcurrido (en ms)
    void move_towards(WorldPosition target, int time);

    virtual void add_time(int time);

    virtual ~Enemy() = default;
};


#endif
