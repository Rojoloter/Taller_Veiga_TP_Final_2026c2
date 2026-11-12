#ifndef GAME_H
#define GAME_H
#include <cstdint>
#include <map>
#include <random>
#include <string>
#include <vector>

#include "../../common/protocol.h"
#include "farm/farm.h"

#include "day_cycle.h"
#include "player.h"


class Game {
    std::string game_name;
    std::map<PlayerId, Player> players;
    uint8_t max_players;
    int farm_width;
    int farm_height;
    Farm farm;
    std::mt19937 generator;
    DayCycle day_cycle;
    // Milisegundos reales que dura un minuto de juego.
    static constexpr int64_t MS_POR_MINUTO_DEFAULT = 700;

    // Pasa al día siguiente. Devuelve el evento para avisarle a los jugadores.
    std::vector<ServerMessage> start_day();

public:
    Game(const std::string& game_name, uint8_t max_players, int farm_width, int farm_height);

    // Agrega un jugador a la partida, si no pertenece ya y si no supera la cantidad maxima
    // permitida
    void add_player(PlayerId player_id, Position initial_position);

    // Mueve un jugador de la partida segun su PlayerId
    void move_player(PlayerId player_id, Direction direction);

    // Elimina a un jugador de la partida. Devuelve los eventos que eso provoque
    // (si era el último que faltaba confirmar, arranca el día nuevo).
    std::vector<ServerMessage> remove_player(PlayerId player_id);

    // Avanza el reloj de la partida dt_ms milisegundos. Devuelve los eventos
    // generados
    std::vector<ServerMessage> tick(int64_t dt_ms);

    // Un jugador confirma que quiere pasar al día siguiente.
    std::vector<ServerMessage> confirm_next_day(PlayerId player_id);

    // Devuelve un mapa con las posiciones de todos los jugadores de la partida
    std::map<PlayerId, Position> get_players_positions() const;

    // Día y hora actuales de la partida.
    TimeUpdatedEvent get_time() const;

    // Inventario de un jugador. Lanza ClientNotInGameError si no está en la partida.
    const Inventory& get_inventory(PlayerId player_id) const;

    // Deshabilito copia
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
};


#endif
