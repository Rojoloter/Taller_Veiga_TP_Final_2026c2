#ifndef PLAYER_H
#define PLAYER_H

#include <utility>

#include "../common/protocol.h"

class Player {
    PlayerId player_id;
    Position player_position;

public:
    Player(PlayerId player_id, Position initial_position);

    // Devuelve la posicion actual del jugador
    Position get_position() const;

    // Mueve al jugador en la direccion indicada
    void move(Direction direction);

    // Deshabilito copia
    Player(const Player&) = delete;
    Player& operator=(const Player&) = delete;

    // Permito moverlo
    Player(Player&&) = default;
    Player& operator=(Player&&) = default;
};


#endif
