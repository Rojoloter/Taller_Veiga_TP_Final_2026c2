#ifndef ENEMY_H
#define ENEMY_H
#include <optional>
#include "../../../common/mineral_type.h"
#include <random>

struct EnemyLoot {
    int gold_coins;
    std::optional<MineralType> mineral; //El unico que droppea mineral es el orco, para el resto de enemigos esto es nullopt
};

class Enemy {
    static constexpr int MIN_GOLD_COINS_DROPPED = 0;
    static constexpr int MAX_GOLD_COINS_DROPPED = 8;

protected:
    int damage_hp;
    int total_hp;
    int current_hp;

public:
    explicit Enemy(int damage_hp, int total_hp);

    //Hace que el enemigo ataque, y devuelve la cantidad de daño que produce
    virtual int attack();

    //Le quita vida al enemigo
    virtual void receive_damage(int damage_hp);

    //Devuelve la vida actual del enemigo
    int get_current_hp() const;

    //Genera el loot que droppea el enemigo muerto
    virtual EnemyLoot generate_loot(std::mt19937& generator) const;

    virtual ~Enemy() = default;
};


#endif
