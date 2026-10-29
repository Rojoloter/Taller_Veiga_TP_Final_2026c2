#ifndef PARTIDA_H
#define PARTIDA_H

#include <cstdint>
#include <map>

#include "../common/message.h"

class Partida {
    std::map<PlayerId, Position> jugadores;
    PlayerId mi_id_;
    void aplicar(const PlayerJoinedEvent& e);
    void aplicar(const PlayerMovedEvent& e);
    void aplicar(const PlayerLeftEvent& e);

public:
    // `mi_id` es el id que asignó el server en el lobby (JoinedEvent).
    explicit Partida(PlayerId mi_id);

    void actualizar(const ServerMessage& msg);

    const std::map<PlayerId, Position>& todos_jugadores() const { return jugadores; }
    PlayerId mi_id() const { return mi_id_; }
};

#endif
