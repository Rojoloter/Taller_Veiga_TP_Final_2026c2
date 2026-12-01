#ifndef GAME_H
#define GAME_H

#include <cstdint>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "../../common/map/map.h"
#include "../../common/messages/events.h"
#include "../../common/messages/types.h"
#include "../config/game_config.h"
#include "../persistance/game_save_data.h"
#include "community_center/community_center.h"
#include "farm/farm.h"

#include "day_cycle.h"
#include "player.h"

// Un casillero de un inventario del server (del jugador o de un cofre), como
// viaja al cliente. Vacío si no hay nada.
InventorySlot to_inventory_slot(const std::optional<ItemStack>& stack);

// Qué pasó al intentar mover a un jugador.
enum class MoveResult {
    BLOCKED,       // no se movió
    MOVED,         // se movió dentro de la misma zona
    CHANGED_ZONE,  // cambió de zona
};

// Lo que pasó en la mina en un tick: los eventos para todos (los enemigos que
// cambiaron) y los jugadores que recibieron daño (a cada uno, su estado nuevo).
struct MineUpdate {
    std::vector<ServerMessage> events;
    std::set<PlayerId> hurt_players;
};

class Game {
    static const DonationSet CROPS_SET;
    static const DonationSet MINERALS_SET;
    static const DonationSet ANIMAL_PRODUCTS_SET;

    std::string game_name;
    std::map<PlayerId, Player> players;
    std::map<PlayerId, Player> disconnected_players;
    uint8_t max_players;
    Map map;
    Farm farm;
    Mine mine;
    std::mt19937 generator;
    // Los valores del juego (server.toml).
    GameConfig config;
    DayCycle day_cycle;
    CommunityCenter community_center;

    // Pasa al día siguiente. Devuelve el evento para avisarle a los jugadores.
    std::vector<ServerMessage> start_day();
    // Pasa el tiempo de la granja y agrega un SoilUpdatedEvent por cada
    // baldosa con cultivo que cambió (empezó a pedir agua o quedó lista).
    void advance_farm(int minutes, std::vector<ServerMessage>& eventos);

    Position spawn_position() const;

    // La baldosa de la puerta de la cabaña en la granja
    std::optional<Position> cabin_door() const;
    // Dónde aparece el jugador al entrar: justo arriba de la salida.
    Position cabin_entrance() const;

    // Las baldosas de la granja donde pueden ir los animales: caminables, sin
    // objetos y sin la baldosa donde aparecen los jugadores, de la más cercana a
    // la puerta de la cabaña a la más lejana (así quedan agrupados cerca de casa).
    std::vector<Position> pasture() const;

    // Si el jugador está parado sobre su propia cama, adentro de la cabaña.
    bool is_in_own_bed(PlayerId player_id, const Player& player) const;
    // Dónde se despierta: sobre su cama si la puso; si no, frente a la cabaña.
    std::pair<ZoneId, Position> wake_up_place(PlayerId player_id) const;

    // Si ningún otro jugador está en esa zona.
    bool is_alone_in(ZoneId zone, PlayerId player_id) const;

    // Pasa al jugador por la salida `tipo` de la zona donde está (a la zona a la
    // que lleva). MOVED si esa salida no lleva a ningún lado (la escalera del
    // último nivel).
    MoveResult take_exit(PlayerId player_id, ObjectType tipo);

public:
    // `config`: los valores de server.toml. Sin config, los de por defecto
    // (los mismos que el archivo inicial).
    Game(const std::string& game_name, uint8_t max_players, Map game_map,
         const GameConfig& config = GameConfig{});

    // Restaura una partida guardada al comenzar un nuevo día
    explicit Game(const GameSaveData& data);

    const GameConfig& get_config() const { return config; }

    // Agrega un jugador en la granja, al lado de la cabaña, y devuelve su posicion.
    Position add_player(PlayerId player_id);

    // Mueve al jugador si la baldosa de destino se puede caminar.
    // Si es una salida, lo pasa a la zona a la que lleva.
    MoveResult move_player(PlayerId player_id, Direction direction);

    // Para el cheat: lo baja al nivel siguiente de la mina, como si bajara la
    // escalera (o al nivel 1, como si entrara, si no está en la mina). False si
    // ya está en el último nivel.
    bool descend_cave(PlayerId player_id);

    // Elimina a un jugador de la partida. Devuelve los eventos que eso provoque
    // (si era el último que faltaba confirmar, arranca el día nuevo).
    std::vector<ServerMessage> remove_player(PlayerId player_id);

    // El jugador, para los sistemas que operan sobre él (market)
    Player& get_player(PlayerId player_id);

    // Avanza el reloj de la partida dt_ms milisegundos. Devuelve los eventos
    // generados
    std::vector<ServerMessage> tick(int64_t dt_ms);

    // Un jugador confirma que quiere pasar al día siguiente.
    std::vector<ServerMessage> confirm_next_day(PlayerId player_id);

    // Posición del jugador dentro de su zona.
    Position get_player_position(PlayerId player_id) const;

    // Devuelve un mapa con las posiciones de todos los jugadores de la partida
    std::map<PlayerId, Position> get_players_positions() const;

    // Todos los animales de la granja, para mandarlos al cliente.
    AnimalsEvent get_animals() const;

    // El mapa entero de la partida.
    const Map& get_map() const { return map; }

    // La zona del mapa donde esta el jugador.
    const Zone& get_player_zone(PlayerId player_id) const;

    // Qué zona es (tipo y nivel), para avisarle a los clientes dónde está.
    ZoneId get_player_zone_id(PlayerId player_id) const;

    // Día y hora actuales de la partida.
    TimeUpdatedEvent get_time() const;

    // Inventario de un jugador. Lanza ClientNotInGameError si no está en la partida.
    Inventory get_inventory(PlayerId player_id) const;

    // Si el jugador puede hacer acciones: no terminó el día y no está desmayado.
    bool can_act(PlayerId player_id) const;

    // Si el jugador está desmayado o despierto, para que todos lo dibujen así.
    // Lanza ClientNotInGameError si no está en la partida.
    PlayerCondition get_player_condition(PlayerId player_id) const;

    // La granja (tierra, cultivos y animales).
    Farm& get_farm() { return farm; }
    const Farm& get_farm() const { return farm; }

    // Saca `quantity` unidades del slot del inventario del jugador.
    void remove_item(PlayerId player_id, int slot, int quantity = 1);
    // Agrega ítems al inventario del jugador.
    void add_item(PlayerId player_id, const Item& item, int quantity);

    // Generador de azar de la partida (calidad de cosechas, oro inicial...).
    std::mt19937& get_generator() { return generator; }

    // El estado de una baldosa de la granja
    SoilUpdatedEvent get_soil_state(Position tile) const;

    // Gasta la energía de una acción del jugador: herido, el doble
    // (Player::spend_action_energy). Si llega a 0, se desmaya.
    void spend_energy(PlayerId player_id, int amount);

    // Vida y energía del jugador, como viajan al cliente.
    PlayerStatusEvent get_status(PlayerId player_id) const;

    // Los muebles de la granja, para mandarlos al cliente.
    FurnitureEvent get_furniture() const;

    // Si hay algún jugador parado en esa baldosa de esa zona.
    bool has_player_at(ZoneId zone, Position tile) const;

    // La mina (rocas, enemigos y trampas de cada nivel).
    Mine& get_mine() { return mine; }
    const Mine& get_mine() const { return mine; }

    // Las rocas que quedan en un nivel de la caverna, para mandarlas al cliente.
    RocksEvent get_rocks(ZoneId zone) const;

    // Los enemigos de un nivel de la caverna, para mandarlos al cliente.
    EnemiesEvent get_enemies(ZoneId zone) const;

    // El loot en el piso de un nivel de la caverna, para mandarlo al cliente.
    LootEvent get_loot(ZoneId zone) const;
    // Las llamas de un nivel de la caverna, para mandarlas al cliente.
    FlamesEvent get_flames(ZoneId zone) const;
    // Las manchas de sangre de un nivel de la caverna, para mandarlas al cliente.
    BloodEvent get_blood(ZoneId zone) const;
    // Los cofres abandonados de un nivel de la caverna, para mandarlos al cliente.
    MineChestsEvent get_mine_chests(ZoneId zone) const;

    // Aparece una manada de orcos cerca de esa baldosa
    bool spawn_orc_pack(ZoneId zone, Position near);

    // Si el jugador está parado sobre loot en la caverna, lo junta
    bool collect_loot(PlayerId id);

    // Pasa el tiempo en los niveles de la caverna donde hay jugadores
    MineUpdate tick_mine(int64_t dt_ms);

    // Devuelve el centro comunitario de la partida
    CommunityCenter& get_community_center();

    // Indica si el beneficio del mercado está vigente hoy
    bool has_market_bonus() const;

    // Obtiene el estado para guardar inmediatamente después de comenzar un nuevo día
    GameSaveData get_save_data() const;


    // Deshabilito copia
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
};


#endif
