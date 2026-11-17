#ifndef PLAYER_H
#define PLAYER_H

#include <utility>

#include "../../common/map.h"
#include "../../common/protocol.h"

class Player {
    PlayerId player_id;
    Position player_position;
    int health = 100;
    int energy = 100;
    Inventory inventory{};
    ZoneId zone;

public:
    Player(PlayerId player_id, Position initial_position, ZoneId zone);

    // Devuelve la posicion actual del jugador
    Position get_position() const;

    // Zona del mapa donde esta el jugador
    ZoneId get_zone() const;

    // Posicion a la que llegaria moviendose en esa direccion (no lo mueve)
    Position position_after(Direction direction) const;

    // Mueve al jugador en la direccion indicada
    void move(Direction direction);

    // Lo pasa a otra zona, en esa posición.
    void teleport(ZoneId new_zone, Position position);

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
