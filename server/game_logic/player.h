#ifndef PLAYER_H
#define PLAYER_H

#include <utility>
#include <vector>

#include "../../common/map/map.h"
#include "../../common/messages/types.h"
#include "../persistance/player_save_date.h"
#include "community_center/donation_set.h"
#include "farm/cabin.h"
#include "farm/farm.h"
#include "inventory/item_inventory.h"
#include "mining/mine.h"
#include "mining/mine_chest.h"

#include "player_stats.h"
#include "world_position.h"

class Player {
    PlayerStats stats;
    PlayerId player_id;
    WorldPosition player_position;
    int health;
    int energy;
    ItemInventory inventory;
    ZoneId zone;
    int gold_coins;
    int attack_cooldown_ms;
    // Cuánto falta para que pueda dar otro paso (ver take_step).
    int step_cooldown_ms;

    void validate_state() const;

public:
    // Con esta parte de la vida o menos está herido (gravemente herido): rinde la
    // mitad, y en la mina cae sangre (enunciado).
    static constexpr double WOUNDED_HEALTH_RATIO = 0.20;
    // Con esta parte de la energía o menos está agotado: camina a la mitad de velocidad.
    static constexpr double EXHAUSTED_ENERGY_RATIO = 0.10;

    // Crea un jugador nuevo
    Player(const PlayerStats& stats, PlayerId player_id, WorldPosition initial_position,
           ZoneId zone, int gold_coins);

    // Restaura un jugador desde sus datos guardados
    explicit Player(const PlayerSaveData& data);

    // Devuelve la posicion actual del jugador
    WorldPosition get_position() const;

    // Zona del mapa donde esta el jugador
    ZoneId get_zone() const;

    // Posicion a la que llegaria moviendose en esa direccion (no lo mueve)
    WorldPosition position_after(Direction direction, int miliseconds) const;

    // Mueve al jugador en la direccion indicada
    void move(Direction direction, int miliseconds);

    // Lo pasa a otra zona, en esa posición.
    void teleport(ZoneId new_zone, WorldPosition position);

    // Indica si el jugador se encuentra inconsciente
    bool is_unconscious() const;

    // Devuelve el inventario del jugador
    const ItemInventory& get_inventory() const;
    ItemInventory& get_inventory();

    // Hace que el jugador reciba daño
    void receive_damage(int damage);

    // Gasta energía del jugador
    void spend_energy(int amount);

    // Si tiene 20% de vida o menos (pero no 0): rinde la mitad (enunciado).
    bool is_wounded() const;

    // Lo que cuesta una acción que cansa: herido, el doble. El ataque y el pico
    // no lo usan: ya rinden la mitad (la mitad de daño, la mitad de avance en la
    // roca), así que terminan cansando el doble por lo que consiguen.
    int action_energy_cost(int base_cost) const;

    // Gasta la energía de una acción (action_energy_cost).
    void spend_action_energy(int base_cost);

    // Devuelve la vida actual del jugador
    int get_health() const;

    // Devuelve la energía actual del jugador
    int get_energy() const;

    // Devuelve la velocidad del jugador
    double get_speed() const;

    // Devuelve la efectividad del jugador (se penaliza si está por debajo de 20% de hp, o es 0 si
    // está inconsciente)
    double get_effectiveness() const;

    // Permite al jugador descansar para recuperar vida y energía
    void rest(bool slept_in_bed);

    // Devuelve la cantidad de monedas que tiene el jugador
    int get_gold_coins() const;

    // Agrega monedas al jugador
    void add_gold_coins(int amount);

    // Permite al jugador gastar monedas
    void spend_gold_coins(int amount);

    // Le permite al jugador comprar un item para su inventario, siempre y cuando tenga las monedas
    // suficientes
    void buy_item(const Item& item, int quantity, int item_price);

    // Permite al jugador vender una cantidad determinada de un slot, siempre y cuando el slot tenga
    // un item, contenga como mínimo esa cantidad, y este sea vendible
    void sell_item(int slot, int quantity, int item_price);

    // Dona una cantidad de items de un slot indicado al donation set
    void donate_to(DonationSet& donation_set, int slot, int quantity);

    // Devuelve el ID del jugador
    PlayerId get_id() const;

    // Agrega todos los items al jugador, o conserva el inventario original si falla
    void receive_items(const std::vector<ItemStack>& items);

    // Aumenta los máximos de vida y energía por un porcentaje indicado
    void increase_max_stats(int percentage);

    // Devuelve la vida máxima del jugador
    int get_max_health() const;

    // Devuelve la energía máxima del jugador
    int get_max_energy() const;

    // Fija la vida o la energía en un valor (para los cheats)
    void set_health(int amount);
    void set_energy(int amount);

    // Recolecta los huevos de una gallina hacia el inventario
    void collect_eggs_from(Farm& farm, uint8_t chicken_index);

    // Ordeña una vaca y guarda la leche en el inventario
    void collect_milk_from(Farm& farm, uint8_t cow_index);

    // Intenta atacar una posición y devuelve el daño hecho. Devuelve 0 si no puede atacar
    int attack(WorldPosition target);

    // Avanza el tiempo de los cooldowns de ataque y de paso, en milisegundos
    void add_time(int time);

    // Si con 10% de energía o menos (pero no 0): camina a la mitad de velocidad.
    bool is_exhausted() const;

    // Si ya terminó el paso anterior y puede dar otro (step_duration_ms).
    bool can_step() const;

    // Arranca un paso: hasta que termine no puede dar otro. Con un margen, porque
    // los pasos que manda el cliente a ritmo pueden llegar un poco amontonados.
    void take_step();

    // Abre el cofre de una mina y recibe las monedas si es la primera vez que fue abierto
    void open_mine_chest(MineChest& chest);

    // Mina una roca y guarda el mineral obtenido en el inventario
    std::optional<MiningResult> mine_rock_in(Mine& mine, int level, int x, int y, int duration,
                                             std::mt19937& generator);

    // Pone el mueble (o decoracion) del slot seleccionado dentro de la cabaña
    void place_furniture_in(Cabin& cabin, int slot, WorldPosition position, int width, int height);

    // Coloca el mueble (o decoracion) del slot seleccionado en el exterior de la granja
    void place_furniture_in(Farm& farm, const Zone& farm_map, int slot, WorldPosition position,
                            int width, int height);

    // Devuelve una copia del estado del jugador para guardarlo
    PlayerSaveData get_save_data() const;

    // Deshabilito copia
    Player(const Player&) = delete;
    Player& operator=(const Player&) = delete;

    // Permito moverlo
    Player(Player&&) = default;
    Player& operator=(Player&&) = default;
};


#endif
