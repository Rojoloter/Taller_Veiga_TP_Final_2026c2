#ifndef GAME_H
#define GAME_H
#include <cstdint>
#include <string>


class Game {
    const std::string name;
    const uint8_t max_players;
    uint8_t current_players;

public:
    Game(const std::string& name, const uint8_t required_players);

    // Indica si la partida ya está completa
    bool is_complete() const;

    // Agrega un jugador a la partida. Si la partida ya está completa, lanza una excepción
    void add_player();

    const std::string& get_name() const;

    uint8_t get_current_players() const;

    uint8_t get_max_players() const;
};


#endif
