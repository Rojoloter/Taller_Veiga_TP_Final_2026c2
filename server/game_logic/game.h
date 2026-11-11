#ifndef GAME_H
#define GAME_H
#include <map>
#include <string>
#include <random>

#include "../../common/protocol.h"

#include "player.h"
#include "farm/farm.h"


class Game {
    std::string game_name;
    std::map<PlayerId, Player> players;
    uint8_t max_players;
    Farm farm;
    std::mt19937 generator;

public:
    Game(const std::string& game_name, uint8_t max_players, int farm_width, int farm_height);

    // Agrega un jugador a la partida, si no pertenece ya y si no supera la cantidad maxima
    // permitida
    void add_player(PlayerId player_id, Position initial_position);

    // Mueve un jugador de la partida segun su PlayerId
    void move_player(PlayerId player_id, Direction direction);

    // Elimina a un jugador de la partida
    void remove_player(PlayerId player_id);

    // Devuelve un mapa con las posiciones de todos los jugadores de la partida
    std::map<PlayerId, Position> get_players_positions() const;

    // Deshabilito copia
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
};


#endif
