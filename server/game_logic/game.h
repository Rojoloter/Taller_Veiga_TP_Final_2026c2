#ifndef GAME_H
#define GAME_H
#include <map>
#include <string>

#include "../../common/map.h"
#include "../../common/protocol.h"

#include "player.h"
#include "farm.h"

// Qué pasó al intentar mover a un jugador.
enum class MoveResult {
    BLOCKED,       // no se movió
    MOVED,         // se movió dentro de la misma zona
    CHANGED_ZONE,  // cambió de zona
};

class Game {
    std::string game_name;
    std::map<PlayerId, Player> players;
    uint8_t max_players;
    Map map;
    Farm farm;

    Position spawn_position() const;

public:
    Game(const std::string& game_name, uint8_t max_players, Map game_map);

    // Agrega un jugador en la granja, al lado de la cabaña, y devuelve su posicion.
    Position add_player(PlayerId player_id);

    // Mueve al jugador si la baldosa de destino se puede caminar. 
    //Si es una salida, lo pasa a la zona a la que lleva.
    MoveResult move_player(PlayerId player_id, Direction direction);

    // Elimina a un jugador de la partida
    void remove_player(PlayerId player_id);

    // Devuelve un mapa con las posiciones de todos los jugadores de la partida
    std::map<PlayerId, Position> get_players_positions() const;

    // La zona del mapa donde esta el jugador.
    const Zone& get_player_zone(PlayerId player_id) const;

    // Deshabilito copia
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
};


#endif
