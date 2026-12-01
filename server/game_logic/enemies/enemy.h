#ifndef ENEMY_H
#define ENEMY_H
#include <optional>
#include <random>

#include "../../../common/game/mineral_type.h"
#include "../world_position.h"

struct EnemyLoot {
    int gold_coins;
    std::optional<MineralType> mineral;  // El unico que droppea mineral es el orco, para el resto
                                         // de enemigos esto es nullopt
};

struct EnemyStats {
    int damage_hp;
    int total_hp;
    double base_speed;
    double attack_range;
    int attack_interval_ms;
    int max_gold_dropped = 8;
};

class Enemy {
    int attack_cooldown_ms;
    bool loot_dropped;
    int id = -1;
    // En rango de ataque cuerpo a cuerpo de su objetivo en este instante (lo
    // actualiza MineRoom en cada tick, para que el cliente lo anime atacando).
    bool in_attack_range = false;

protected:
    EnemyStats stats;
    int current_hp;
    WorldPosition position;

    // Intenta iniciar un ataque al objetivo. Devuelve true si lo logró, false en caso contrario
    bool try_start_attack(WorldPosition target);

    // Genera el loot que droppea el enemigo muerto
    virtual EnemyLoot generate_loot(std::mt19937& generator) const;

    explicit Enemy(const EnemyStats& stats, WorldPosition initial_position);

    // Habilito movimiento desde las clases hijas
    Enemy(Enemy&&) noexcept = default;
    Enemy& operator=(Enemy&&) noexcept = default;

public:
    // Hace que el enemigo ataque a un objetivo, y devuelve la cantidad de daño que produce a dicho
    // objetivo
    virtual int attack(WorldPosition target);

    // Le quita vida al enemigo
    virtual void receive_damage(int damage);

    // Devuelve la vida actual del enemigo
    int get_current_hp() const;

    // La vida con la que aparece (para la barra de vida del cliente).
    int get_max_hp() const;

    // Entrega el loot una sola vez por enemigo, devuelve nullopt si el loot ya se había entregado
    std::optional<EnemyLoot> drop_loot(std::mt19937& generator);

    // Devuelve la posicion actual del enemigo
    WorldPosition get_position() const;

    // Devuelve la velocidad del enemigo
    virtual double get_speed() const;

    // Desplaza al enemigo hacia el objetivo. Se mueve una cantidad dependiente del tiempo
    // transcurrido (en ms)
    void move_towards(WorldPosition target, int time);

    virtual void add_time(int time);

    // Id del enemigo dentro de su sala
    int get_id() const;
    void set_id(int new_id);

    bool is_alive() const;

    // Hasta dónde pega, en baldosas
    double get_attack_range() const;

    // Si está en rango de ataque cuerpo a cuerpo de algún jugador ahora mismo
    // (para la animación del cliente: ataca en loop mientras lo tiene cerca).
    bool is_attacking() const;
    // MineRoom avisa si lo tiene a su objetivo más cercano en rango, en cada tick.
    void set_attacking(bool in_range);

    // Deshabilito copia
    Enemy(const Enemy&) = delete;
    Enemy& operator=(const Enemy&) = delete;

    virtual ~Enemy() = default;
};


#endif
