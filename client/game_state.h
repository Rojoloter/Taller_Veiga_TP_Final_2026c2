#ifndef GAME_STATE_H
#define GAME_STATE_H

#include <map>

#include "../common/map.h"
#include "../common/message.h"

#include "character.h"
// Lo que el cliente sabe de la partida, armado solo con los eventos del server.
class GameState {
    PlayerId mi_id_;
    std::map<PlayerId, Position> jugadores;
    std::map<PlayerId, Hairstyle> peinados;
    // Zona del mapa donde está el jugador.
    Zone zona;
    void apply(const PlayerJoinedEvent& e);
    void apply(const PlayerMovedEvent& e);
    void apply(const PlayerLeftEvent& e);
    void apply(const ZoneEvent& e);

public:
    // `mi_id` es el id que asignó el server en el lobby (JoinedEvent).
    explicit GameState(PlayerId mi_id);

    void update(const ServerMessage& msg);

    const std::map<PlayerId, Position>& get_players() const { return jugadores; }
    PlayerId get_my_id() const { return mi_id_; }
    Hairstyle get_hairstyle(PlayerId id) const;
    const Zone& get_zone() const { return zona; }
};

#endif
