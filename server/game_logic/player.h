#ifndef PLAYER_H
#define PLAYER_H

#include "../../common/protocol.h"

class Player {
    PlayerId player_id;
    Position player_position;
    int health = 100;
    int energy = 100;
    Inventory inventory{};
public:
    Player(PlayerId player_id, Position initial_position);

    // Devuelve la posicion actual del jugador
    Position get_position() const;

    // Mueve al jugador en la direccion indicada
    void move(Direction direction);

    bool is_unconscious() const { return health <= 0 || energy <= 0; }
    const Inventory& get_inventory() const { return inventory; }

    // Deshabilito copia
    Player(const Player&) = delete;
    Player& operator=(const Player&) = delete;

    // Permito moverlo
    Player(Player&&) = default;
    Player& operator=(Player&&) = default;
};


#endif
